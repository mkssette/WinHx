#include "winhx_internal.h"

namespace winhx::internal {

static inline unsigned int colorToArgb(Color c) {
  return ((unsigned int)c.A << 24) | ((unsigned int)c.R << 16) | ((unsigned int)c.G << 8) | (unsigned int)c.B;
}

AccentPalette queryUserAccentPalette() {
  AccentPalette p{ 0xFF0078D4, 0xFF47B3E6, 0xFF60CDFF, 0xFF88DCFF, 0xFF005A9E, 0xFF004275, 0xFF0A131A, true };
  try {
    Windows::UI::ViewManagement::UISettings ui;
    auto bg = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::Background);
    p.systemDark = bg.R < 128;

    auto cAcc = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::Accent);
    auto cL1  = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::AccentLight1);
    auto cL2  = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::AccentLight2);
    auto cL3  = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::AccentLight3);
    auto cD1  = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::AccentDark1);
    auto cD2  = ui.GetColorValue(Windows::UI::ViewManagement::UIColorType::AccentDark2);

    p.accent = colorToArgb(cAcc);
    p.light1 = colorToArgb(cL1);
    p.light2 = colorToArgb(cL2);
    p.light3 = colorToArgb(cL3);
    p.dark1  = colorToArgb(cD1);
    p.dark2  = colorToArgb(cD2);

    double lum = 0.299 * cL2.R + 0.587 * cL2.G + 0.114 * cL2.B;
    p.onAccentLight2 = lum > 145.0 ? 0xFF0A131A : 0xFFFFFFFF;
  } catch (...) {}
  return p;
}

static void setResBrush(ResourceDictionary const& res, const wchar_t* key, unsigned int argb) {
  try {
    auto k = box_value(key);
    if (res.HasKey(k)) {
      if (auto sb = res.Lookup(k).try_as<SolidColorBrush>()) {
        sb.Color(argbColor(argb));
        return;
      }
    }
    res.Insert(k, makeBrush(argb));
  } catch (...) {}
}

static unsigned int shiftChannel(unsigned int argb, int delta) {
  auto clampByte = [](int v) -> unsigned int {
    return v < 0 ? 0u : (v > 255 ? 255u : static_cast<unsigned int>(v));
  };
  unsigned int a = (argb >> 24) & 0xFF;
  unsigned int r = clampByte(static_cast<int>((argb >> 16) & 0xFF) + delta);
  unsigned int g = clampByte(static_cast<int>((argb >> 8) & 0xFF) + delta);
  unsigned int b = clampByte(static_cast<int>(argb & 0xFF) + delta);
  return (a << 24) | (r << 16) | (g << 8) | b;
}

static void applyButtonBrushes(Button const& btn, unsigned int bg, unsigned int over, unsigned int pressed, unsigned int fg) {
  if (!btn) return;
  try {
    auto res = btn.Resources();
    btn.Background(makeBrush(bg));
    btn.Foreground(makeBrush(fg));
    btn.BorderBrush(makeBrush(0x28FFFFFF));
    setResBrush(res, L"ButtonBackground", bg);
    setResBrush(res, L"ButtonBackgroundPointerOver", over);
    setResBrush(res, L"ButtonBackgroundPressed", pressed);
    setResBrush(res, L"ButtonForeground", fg);
    setResBrush(res, L"ButtonForegroundPointerOver", fg);
    setResBrush(res, L"ButtonForegroundPressed", fg);
    setResBrush(res, L"ButtonBorderBrush", 0x30FFFFFF);
    setResBrush(res, L"ButtonBorderBrushPointerOver", 0x44FFFFFF);
  } catch (...) {}
}

static void applyAutoButtonColor(Button const& btn, unsigned int bgArgb, bool hasFg, unsigned int fgArgb) {
  unsigned int over = shiftChannel(bgArgb, 22);
  unsigned int pressed = shiftChannel(bgArgb, -24);
  unsigned int fg = fgArgb;
  if (!hasFg) {
    unsigned int r = (bgArgb >> 16) & 0xFF;
    unsigned int g = (bgArgb >> 8) & 0xFF;
    unsigned int b = bgArgb & 0xFF;
    double lum = 0.299 * r + 0.587 * g + 0.114 * b;
    fg = lum > 145.0 ? 0xFF0A131A : 0xFFFFFFFF;
  }
  applyButtonBrushes(btn, bgArgb, over, pressed, fg);
}

void applyAccentButtonBrushes(Button const& btn, AccentPalette const& pal) {
  applyButtonBrushes(btn, pal.light2, pal.light3, pal.light1, pal.onAccentLight2);
}

Brush makeAcrylicBrush(unsigned int tintArgb, double tintOpacity, bool hostBackdrop) {
  try {
    bool useHost = hostBackdrop && detectWindowsBuild() >= 22000;
    AcrylicBrush ab;
    ab.BackgroundSource(useHost ? AcrylicBackgroundSource::HostBackdrop : AcrylicBackgroundSource::Backdrop);
    ab.TintColor(argbColor(tintArgb));
    ab.TintOpacity(tintOpacity);
    ab.FallbackColor(argbColor(tintArgb));
    return ab;
  } catch (...) {
    return makeBrush(tintArgb);
  }
}

void applyWindowBackdrop(HWND hwnd, int mode) {
  int build = detectWindowsBuild();
  BOOL dark = TRUE;
  if (build >= 19041) {
    DwmSetWindowAttribute(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
  } else if (build >= 17763) {
    DwmSetWindowAttribute(hwnd, 19 /* Win10 1809/1903 dark mode */, &dark, sizeof(dark));
  }

  if (build >= 22621) {
    MARGINS margins = mode > 0 ? MARGINS{ -1, -1, -1, -1 } : MARGINS{ 0, 0, 0, 0 };
    DwmExtendFrameIntoClientArea(hwnd, &margins);
    int backdrop = mode == 1 ? 2 : (mode == 2 ? 3 : (mode == 3 ? 4 : 1));
    DwmSetWindowAttribute(hwnd, 38 /* DWMWA_SYSTEMBACKDROP_TYPE */, &backdrop, sizeof(backdrop));
  } else if (build >= 22000) {
    MARGINS margins = mode > 0 ? MARGINS{ -1, -1, -1, -1 } : MARGINS{ 0, 0, 0, 0 };
    DwmExtendFrameIntoClientArea(hwnd, &margins);
    BOOL mica = mode > 0 ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, 1029 /* Win11 21H2 DWMWA_MICA_EFFECT */, &mica, sizeof(mica));
  }
}

void applyWin11SliderTemplate(Slider const& sl) {
  if (!sl) return;
  try {
    static constexpr wchar_t kSliderTemplate[] = LR"xaml(
<ControlTemplate xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                 xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
                 TargetType="Slider">
  <Grid Margin="{TemplateBinding Padding}">
    <VisualStateManager.VisualStateGroups>
      <VisualStateGroup x:Name="CommonStates">
        <VisualState x:Name="Normal"/>
        <VisualState x:Name="PointerOver">
          <Storyboard>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="HorizontalTrackRect" Storyboard.TargetProperty="Fill">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource SliderTrackFillPointerOver}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="HorizontalDecreaseRect" Storyboard.TargetProperty="Fill">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource SliderTrackValueFillPointerOver}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="HorizontalThumb" Storyboard.TargetProperty="Background">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource SliderThumbBackgroundPointerOver}"/>
            </ObjectAnimationUsingKeyFrames>
          </Storyboard>
        </VisualState>
        <VisualState x:Name="Pressed">
          <Storyboard>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="HorizontalTrackRect" Storyboard.TargetProperty="Fill">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource SliderTrackFillPressed}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="HorizontalDecreaseRect" Storyboard.TargetProperty="Fill">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource SliderTrackValueFillPressed}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="HorizontalThumb" Storyboard.TargetProperty="Background">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource SliderThumbBackgroundPressed}"/>
            </ObjectAnimationUsingKeyFrames>
          </Storyboard>
        </VisualState>
        <VisualState x:Name="Disabled">
          <Storyboard>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="HorizontalTrackRect" Storyboard.TargetProperty="Fill">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource SliderTrackFillDisabled}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="HorizontalDecreaseRect" Storyboard.TargetProperty="Fill">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource SliderTrackValueFillDisabled}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="HorizontalThumb" Storyboard.TargetProperty="Background">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource SliderThumbBackgroundDisabled}"/>
            </ObjectAnimationUsingKeyFrames>
          </Storyboard>
        </VisualState>
      </VisualStateGroup>
    </VisualStateManager.VisualStateGroups>
    <Grid x:Name="SliderContainer" Background="Transparent">
      <Grid x:Name="HorizontalTemplate" MinHeight="32">
        <Grid.ColumnDefinitions>
          <ColumnDefinition Width="Auto"/>
          <ColumnDefinition Width="Auto"/>
          <ColumnDefinition Width="*"/>
        </Grid.ColumnDefinitions>
        <Grid.RowDefinitions>
          <RowDefinition Height="*"/>
          <RowDefinition Height="Auto"/>
          <RowDefinition Height="*"/>
        </Grid.RowDefinitions>
        <Rectangle x:Name="HorizontalTrackRect" Grid.Row="1" Grid.ColumnSpan="3" Height="4" RadiusX="2" RadiusY="2" Fill="{ThemeResource SliderTrackFill}"/>
        <Rectangle x:Name="HorizontalDecreaseRect" Grid.Row="1" Grid.Column="0" Height="4" RadiusX="2" RadiusY="2" Fill="{ThemeResource SliderTrackValueFill}"/>
        <Thumb x:Name="HorizontalThumb" Grid.RowSpan="3" Grid.Column="1" Width="20" Height="20" DataContext="{TemplateBinding Value}" Background="{ThemeResource SliderThumbBackground}">
          <Thumb.Template>
            <ControlTemplate TargetType="Thumb">
              <Border Width="20" Height="20" CornerRadius="10" Background="#FF454545" BorderBrush="#28FFFFFF" BorderThickness="1">
                <Ellipse Width="12" Height="12" HorizontalAlignment="Center" VerticalAlignment="Center" Fill="{TemplateBinding Background}"/>
              </Border>
            </ControlTemplate>
          </Thumb.Template>
        </Thumb>
      </Grid>
      <Grid x:Name="VerticalTemplate" Visibility="Collapsed"/>
    </Grid>
  </Grid>
</ControlTemplate>
)xaml";
    if (auto tmpl = XamlReader::Load(kSliderTemplate).try_as<ControlTemplate>()) {
      sl.Template(tmpl);
    }
  } catch (...) {}
}

void applyWin11ProgressTemplate(ProgressBar const& pb) {
  if (!pb) return;
  try {
    static constexpr wchar_t kProgressTemplate[] = LR"xaml(
<ControlTemplate xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                 xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
                 TargetType="ProgressBar">
  <Grid MinHeight="4">
    <VisualStateManager.VisualStateGroups>
      <VisualStateGroup x:Name="CommonStates">
        <VisualState x:Name="Determinate"/>
        <VisualState x:Name="Updating"/>
      </VisualStateGroup>
    </VisualStateManager.VisualStateGroups>
    <Border x:Name="DeterminateRoot"
            Background="{TemplateBinding Background}"
            BorderBrush="{TemplateBinding BorderBrush}"
            BorderThickness="{TemplateBinding BorderThickness}"
            CornerRadius="2">
      <Rectangle x:Name="ProgressBarIndicator"
                 Fill="{TemplateBinding Foreground}"
                 RadiusX="2"
                 RadiusY="2"
                 HorizontalAlignment="Left"/>
    </Border>
  </Grid>
</ControlTemplate>
)xaml";
    if (auto tmpl = XamlReader::Load(kProgressTemplate).try_as<ControlTemplate>()) {
      pb.Template(tmpl);
    }
  } catch (...) {}
}

void applyWin11CheckBoxTemplate(CheckBox const& cb) {
  if (!cb) return;
  try {
    std::wstring xaml = LR"xaml(
<ControlTemplate xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                 xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
                 TargetType="CheckBox">
  <Grid x:Name="RootGrid" Background="Transparent" MinHeight="32">
    <VisualStateManager.VisualStateGroups>
      <VisualStateGroup x:Name="CombinedStates">
        <VisualState x:Name="UncheckedNormal">
          <Storyboard>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="Background">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundFillUnchecked}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="BorderBrush">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundStrokeUnchecked}"/>
            </ObjectAnimationUsingKeyFrames>
            <DoubleAnimation Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Opacity" To="0" Duration="0"/>
          </Storyboard>
        </VisualState>
        <VisualState x:Name="UncheckedPointerOver">
          <Storyboard>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="Background">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundFillUncheckedPointerOver}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="BorderBrush">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundStrokeUncheckedPointerOver}"/>
            </ObjectAnimationUsingKeyFrames>
            <DoubleAnimation Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Opacity" To="0" Duration="0"/>
          </Storyboard>
        </VisualState>
        <VisualState x:Name="UncheckedPressed">
          <Storyboard>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="Background">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundFillUncheckedPressed}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="BorderBrush">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundStrokeUncheckedPressed}"/>
            </ObjectAnimationUsingKeyFrames>
            <DoubleAnimation Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Opacity" To="0" Duration="0"/>
          </Storyboard>
        </VisualState>
        <VisualState x:Name="UncheckedDisabled">
          <Storyboard>
            <DoubleAnimation Storyboard.TargetName="RootGrid" Storyboard.TargetProperty="Opacity" To="0.45" Duration="0"/>
            <DoubleAnimation Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Opacity" To="0" Duration="0"/>
          </Storyboard>
        </VisualState>
)xaml";
    xaml += LR"xaml(
        <VisualState x:Name="CheckedNormal">
          <Storyboard>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="Background">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundFillChecked}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="BorderBrush">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundStrokeChecked}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Foreground">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckGlyphForegroundChecked}"/>
            </ObjectAnimationUsingKeyFrames>
            <DoubleAnimation Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Opacity" To="1" Duration="0"/>
          </Storyboard>
        </VisualState>
        <VisualState x:Name="CheckedPointerOver">
          <Storyboard>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="Background">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundFillCheckedPointerOver}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="BorderBrush">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundStrokeCheckedPointerOver}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Foreground">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckGlyphForegroundCheckedPointerOver}"/>
            </ObjectAnimationUsingKeyFrames>
            <DoubleAnimation Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Opacity" To="1" Duration="0"/>
          </Storyboard>
        </VisualState>
        <VisualState x:Name="CheckedPressed">
          <Storyboard>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="Background">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundFillCheckedPressed}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="BorderBrush">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundStrokeCheckedPressed}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Foreground">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckGlyphForegroundCheckedPressed}"/>
            </ObjectAnimationUsingKeyFrames>
            <DoubleAnimation Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Opacity" To="1" Duration="0"/>
          </Storyboard>
        </VisualState>
)xaml";
    xaml += LR"xaml(
        <VisualState x:Name="CheckedDisabled">
          <Storyboard>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="Background">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundFillChecked}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="NormalBox" Storyboard.TargetProperty="BorderBrush">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckBackgroundStrokeChecked}"/>
            </ObjectAnimationUsingKeyFrames>
            <ObjectAnimationUsingKeyFrames Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Foreground">
              <DiscreteObjectKeyFrame KeyTime="0" Value="{ThemeResource CheckBoxCheckGlyphForegroundChecked}"/>
            </ObjectAnimationUsingKeyFrames>
            <DoubleAnimation Storyboard.TargetName="RootGrid" Storyboard.TargetProperty="Opacity" To="0.45" Duration="0"/>
            <DoubleAnimation Storyboard.TargetName="CheckGlyph" Storyboard.TargetProperty="Opacity" To="1" Duration="0"/>
          </Storyboard>
        </VisualState>
      </VisualStateGroup>
    </VisualStateManager.VisualStateGroups>
    <Grid.ColumnDefinitions>
      <ColumnDefinition Width="20"/>
      <ColumnDefinition Width="*"/>
    </Grid.ColumnDefinitions>
    <Border x:Name="NormalBox"
            Width="20"
            Height="20"
            CornerRadius="4"
            BorderThickness="1"
            VerticalAlignment="Center"
            Background="{ThemeResource CheckBoxCheckBackgroundFillUnchecked}"
            BorderBrush="{ThemeResource CheckBoxCheckBackgroundStrokeUnchecked}">
      <FontIcon x:Name="CheckGlyph"
                FontFamily="Segoe Fluent Icons, Segoe MDL2 Assets"
                Glyph="&#xE73E;"
                FontSize="12"
                HorizontalAlignment="Center"
                VerticalAlignment="Center"
                Foreground="{ThemeResource CheckBoxCheckGlyphForegroundChecked}"
                Opacity="0"/>
    </Border>
    <ContentPresenter x:Name="ContentPresenter"
                      Grid.Column="1"
                      Content="{TemplateBinding Content}"
                      ContentTemplate="{TemplateBinding ContentTemplate}"
                      ContentTransitions="{TemplateBinding ContentTransitions}"
                      Foreground="{TemplateBinding Foreground}"
                      Margin="8,0,0,0"
                      HorizontalAlignment="Left"
                      VerticalAlignment="Center"
                      TextWrapping="Wrap"/>
  </Grid>
</ControlTemplate>
)xaml";
    if (auto tmpl = XamlReader::Load(hstring(xaml)).try_as<ControlTemplate>()) {
      cb.Template(tmpl);
    }
  } catch (...) {}
}

static void populateThemeDictionary(ResourceDictionary const& res, AccentPalette const& pal) {
  if (!res) return;
  auto setBrush = [&](const wchar_t* key, unsigned int argb) {
    setResBrush(res, key, argb);
  };

  try {
    res.Insert(box_value(L"SystemAccentColor"), box_value(argbColor(pal.accent)));
    res.Insert(box_value(L"SystemAccentColorLight1"), box_value(argbColor(pal.light1)));
    res.Insert(box_value(L"SystemAccentColorLight2"), box_value(argbColor(pal.light2)));
    res.Insert(box_value(L"SystemAccentColorLight3"), box_value(argbColor(pal.light3)));
    res.Insert(box_value(L"SystemAccentColorDark1"), box_value(argbColor(pal.dark1)));
    res.Insert(box_value(L"SystemAccentColorDark2"), box_value(argbColor(pal.dark2)));
  } catch (...) {}

  setBrush(L"DefaultTextForegroundThemeBrush", 0xFFFFFFFF);
  setBrush(L"SystemControlForegroundBaseHighBrush", 0xFFFFFFFF);
  setBrush(L"SystemControlForegroundBaseMediumHighBrush", 0xD0FFFFFF);
  setBrush(L"SystemControlHighlightBaseHighBrush", 0xFFFFFFFF);
  setBrush(L"SystemControlHighlightAltBaseHighBrush", 0xFFFFFFFF);
  setBrush(L"SystemControlPageTextBaseHighBrush", 0xFFFFFFFF);
  setBrush(L"SystemControlPageTextBaseMediumBrush", 0xB8FFFFFF);
  setBrush(L"TextControlForeground", 0xFFFFFFFF);
  setBrush(L"TextControlForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"TextControlForegroundFocused", 0xFFFFFFFF);
  setBrush(L"TextControlForegroundDisabled", 0x66FFFFFF);
  setBrush(L"TextControlPlaceholderForeground", 0x88FFFFFF);
  setBrush(L"TextControlPlaceholderForegroundPointerOver", 0x99FFFFFF);
  setBrush(L"TextControlPlaceholderForegroundFocused", 0x77FFFFFF);
  setBrush(L"TextControlPlaceholderForegroundDisabled", 0x55FFFFFF);

  setBrush(L"ButtonBackground", 0x12FFFFFF);
  setBrush(L"ButtonBackgroundPointerOver", 0x1BFFFFFF);
  setBrush(L"ButtonBackgroundPressed", 0x0CFFFFFF);
  setBrush(L"ButtonBackgroundDisabled", 0x08FFFFFF);
  setBrush(L"ButtonBorderBrush", 0x22FFFFFF);
  setBrush(L"ButtonBorderBrushPointerOver", 0x36FFFFFF);
  setBrush(L"ButtonBorderBrushPressed", 0x18FFFFFF);
  setBrush(L"ButtonForeground", 0xFFFFFFFF);
  setBrush(L"ButtonForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"ButtonForegroundPressed", 0xD0FFFFFF);
  setBrush(L"ButtonForegroundDisabled", 0x5DFFFFFF);

  setBrush(L"TextControlBackground", 0x10FFFFFF);
  setBrush(L"TextControlBackgroundPointerOver", 0x18FFFFFF);
  setBrush(L"TextControlBackgroundFocused", 0xE614141A);
  setBrush(L"TextControlBackgroundDisabled", 0x08FFFFFF);
  setBrush(L"TextControlBorderBrush", 0x24FFFFFF);
  setBrush(L"TextControlBorderBrushPointerOver", 0x38FFFFFF);
  setBrush(L"TextControlBorderBrushFocused", pal.light2);

  setBrush(L"ComboBoxForeground", 0xFFFFFFFF);
  setBrush(L"ComboBoxForegroundFocused", 0xFFFFFFFF);
  setBrush(L"ComboBoxForegroundFocusedPressed", 0xFFFFFFFF);
  setBrush(L"ComboBoxForegroundDisabled", 0x66FFFFFF);
  setBrush(L"ComboBoxPlaceHolderForeground", 0x88FFFFFF);
  setBrush(L"ComboBoxPlaceHolderForegroundFocusedPressed", 0x88FFFFFF);
  setBrush(L"ComboBoxDropDownForeground", 0xFFFFFFFF);
  setBrush(L"ComboBoxDropDownGlyphForeground", 0xD0FFFFFF);
  setBrush(L"ComboBoxDropDownGlyphForegroundFocused", 0xFFFFFFFF);
  setBrush(L"ComboBoxDropDownGlyphForegroundFocusedPressed", 0xFFFFFFFF);
  setBrush(L"ComboBoxBackground", 0x12FFFFFF);
  setBrush(L"ComboBoxBackgroundPointerOver", 0x1BFFFFFF);
  setBrush(L"ComboBoxBackgroundPressed", 0x0CFFFFFF);
  setBrush(L"ComboBoxBackgroundFocused", 0x18FFFFFF);
  setBrush(L"ComboBoxBorderBrush", 0x22FFFFFF);
  setBrush(L"ComboBoxBorderBrushPointerOver", 0x36FFFFFF);
  setBrush(L"ComboBoxBorderBrushFocused", pal.light2);
  setBrush(L"ComboBoxDropDownBackground", 0xFF2B2B33);
  setBrush(L"ComboBoxDropDownBorderBrush", 0x28FFFFFF);
  setBrush(L"ComboBoxItemForeground", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundPressed", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundSelected", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundSelectedUnfocused", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundSelectedPointerOver", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemForegroundSelectedPressed", 0xFFFFFFFF);
  setBrush(L"ComboBoxItemBackgroundPointerOver", 0x14FFFFFF);
  setBrush(L"ComboBoxItemBackgroundSelected", 0x22FFFFFF);
  setBrush(L"ComboBoxItemBackgroundSelectedUnfocused", 0x1AFFFFFF);
  setBrush(L"ComboBoxItemBackgroundSelectedPointerOver", 0x2CFFFFFF);
  setBrush(L"ComboBoxItemPillFill", pal.light2);

  setBrush(L"NavigationViewSelectionIndicatorForeground", pal.light2);
  setBrush(L"NavigationViewItemForeground", 0xE8FFFFFF);
  setBrush(L"NavigationViewItemForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundPressed", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundChecked", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundCheckedPointerOver", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundCheckedPressed", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundSelected", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundSelectedUnfocused", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundSelectedPointerOver", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemForegroundSelectedPressed", 0xFFFFFFFF);
  setBrush(L"NavigationViewItemBackgroundPointerOver", 0x10FFFFFF);
  setBrush(L"NavigationViewItemBackgroundPressed", 0x0AFFFFFF);
  setBrush(L"NavigationViewItemBackgroundSelected", 0x16FFFFFF);
  setBrush(L"NavigationViewItemBackgroundSelectedUnfocused", 0x14FFFFFF);
  setBrush(L"NavigationViewItemBackgroundSelectedPointerOver", 0x1EFFFFFF);

  setBrush(L"ToggleSwitchContentForeground", 0xFFFFFFFF);
  setBrush(L"ToggleSwitchContentForegroundDisabled", 0x66FFFFFF);
  setBrush(L"ToggleSwitchHeaderForeground", 0xFFFFFFFF);
  setBrush(L"ToggleSwitchFillOn", pal.light2);
  setBrush(L"ToggleSwitchFillOnPointerOver", pal.light3);
  setBrush(L"ToggleSwitchFillOnPressed", pal.light1);
  setBrush(L"ToggleSwitchKnobFillOn", pal.onAccentLight2);
  setBrush(L"ToggleSwitchKnobFillOnPointerOver", pal.onAccentLight2);
  setBrush(L"ToggleSwitchKnobFillOnPressed", pal.onAccentLight2);
  setBrush(L"ToggleSwitchFillOff", 0x00000000);
  setBrush(L"ToggleSwitchFillOffPointerOver", 0x12FFFFFF);
  setBrush(L"ToggleSwitchFillOffPressed", 0x1CFFFFFF);
  setBrush(L"ToggleSwitchStrokeOff", 0x8FFFFFFF);
  setBrush(L"ToggleSwitchStrokeOffPointerOver", 0xB8FFFFFF);
  setBrush(L"ToggleSwitchStrokeOffPressed", 0xCCFFFFFF);
  setBrush(L"ToggleSwitchKnobFillOff", 0xCCFFFFFF);
  setBrush(L"ToggleSwitchKnobFillOffPointerOver", 0xFFFFFFFF);
  setBrush(L"ToggleSwitchKnobFillOffPressed", 0xFFFFFFFF);
  setBrush(L"ToggleSwitchContainerBackground", 0x00000000);
  setBrush(L"ToggleSwitchContainerBackgroundPointerOver", 0x00000000);
  setBrush(L"ToggleSwitchContainerBackgroundPressed", 0x00000000);
  setBrush(L"ToggleSwitchContainerBackgroundDisabled", 0x00000000);

  setBrush(L"CheckBoxBackgroundUnchecked", 0x00000000);
  setBrush(L"CheckBoxBackgroundUncheckedPointerOver", 0x00000000);
  setBrush(L"CheckBoxBackgroundUncheckedPressed", 0x00000000);
  setBrush(L"CheckBoxBackgroundUncheckedDisabled", 0x00000000);
  setBrush(L"CheckBoxBackgroundChecked", 0x00000000);
  setBrush(L"CheckBoxBackgroundCheckedPointerOver", 0x00000000);
  setBrush(L"CheckBoxBackgroundCheckedPressed", 0x00000000);
  setBrush(L"CheckBoxBackgroundCheckedDisabled", 0x00000000);
  setBrush(L"CheckBoxForeground", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundPointerOver", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundPressed", 0xE0FFFFFF);
  setBrush(L"CheckBoxForegroundUnchecked", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundUncheckedPointerOver", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundUncheckedPressed", 0xE0FFFFFF);
  setBrush(L"CheckBoxForegroundChecked", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundCheckedPointerOver", 0xFFFFFFFF);
  setBrush(L"CheckBoxForegroundCheckedPressed", 0xE0FFFFFF);
  setBrush(L"CheckBoxCheckBackgroundFillUnchecked", 0x00000000);
  setBrush(L"CheckBoxCheckBackgroundFillUncheckedPointerOver", 0x12FFFFFF);
  setBrush(L"CheckBoxCheckBackgroundFillUncheckedPressed", 0x1CFFFFFF);
  setBrush(L"CheckBoxCheckBackgroundStrokeUnchecked", 0x8FFFFFFF);
  setBrush(L"CheckBoxCheckBackgroundStrokeUncheckedPointerOver", 0xB8FFFFFF);
  setBrush(L"CheckBoxCheckBackgroundStrokeUncheckedPressed", 0xCCFFFFFF);
  setBrush(L"CheckBoxCheckBackgroundFillChecked", pal.light2);
  setBrush(L"CheckBoxCheckBackgroundFillCheckedPointerOver", pal.light3);
  setBrush(L"CheckBoxCheckBackgroundFillCheckedPressed", pal.light1);
  setBrush(L"CheckBoxCheckBackgroundStrokeChecked", pal.light2);
  setBrush(L"CheckBoxCheckBackgroundStrokeCheckedPointerOver", pal.light3);
  setBrush(L"CheckBoxCheckBackgroundStrokeCheckedPressed", pal.light1);
  setBrush(L"CheckBoxCheckGlyphForegroundChecked", pal.onAccentLight2);
  setBrush(L"CheckBoxCheckGlyphForegroundCheckedPointerOver", pal.onAccentLight2);
  setBrush(L"CheckBoxCheckGlyphForegroundCheckedPressed", pal.onAccentLight2);

  setBrush(L"SliderTrackValueFill", pal.light2);
  setBrush(L"SliderTrackValueFillPointerOver", pal.light3);
  setBrush(L"SliderTrackValueFillPressed", pal.light1);
  setBrush(L"SliderTrackValueFillDisabled", 0x40FFFFFF);
  setBrush(L"SliderThumbBackground", pal.light2);
  setBrush(L"SliderThumbBackgroundPointerOver", pal.light3);
  setBrush(L"SliderThumbBackgroundPressed", pal.light1);
  setBrush(L"SliderThumbBackgroundDisabled", 0xFF77777E);
  setBrush(L"SliderTrackFill", 0x55FFFFFF);
  setBrush(L"SliderTrackFillPointerOver", 0x77FFFFFF);
  setBrush(L"SliderTrackFillPressed", 0x44FFFFFF);
  setBrush(L"SliderTrackFillDisabled", 0x22FFFFFF);
  setBrush(L"ProgressBarForeground", pal.light2);
  setBrush(L"ProgressBarBackground", 0x38FFFFFF);
}

void applyWin11ThemeResources(FrameworkElement const& fe) {
  if (!fe) return;
  try {
    AccentPalette pal = queryUserAccentPalette();
    populateThemeDictionary(fe.Resources(), pal);
    if (auto app = Application::Current()) {
      populateThemeDictionary(app.Resources(), pal);
    }
  } catch (...) {}
}

void refreshThemePalette() {
  if (g_rootElem) applyWin11ThemeResources(g_rootElem);
  AccentPalette pal = queryUserAccentPalette();
  for (int id : g_accentButtons) {
    if (auto btn = getObj<Button>(id)) applyAccentButtonBrushes(btn, pal);
  }
}

} // namespace winhx::internal

using namespace winhx::internal;

unsigned int winhx_get_accent_color(int shade) {
  AccentPalette pal = queryUserAccentPalette();
  switch (shade) {
    case 0: return pal.accent;
    case 1: return pal.light1;
    case 3: return pal.light3;
    case -1: return pal.dark1;
    case -2: return pal.dark2;
    default: return pal.light2;
  }
}

int winhx_is_system_dark() {
  return queryUserAccentPalette().systemDark ? 1 : 0;
}

void winhx_set_window_backdrop(int mode) {
  bool isWin11 = detectWindowsBuild() >= 22000;
  if (g_mainHwnd) applyWindowBackdrop(g_mainHwnd, mode);
  if (g_navHandle > 0) {
    if (!isWin11) {
      if (mode == 2) {
        winhx_set_acrylic(g_navHandle, 0xFF16161C, 0.78, 0);
      } else {
        winhx_set_background(g_navHandle, 0xFF18181D);
      }
      return;
    }
    if (mode == 2) {
      winhx_set_acrylic(g_navHandle, 0xFF16161C, 0.72, 1);
    } else if (mode == 0) {
      winhx_set_background(g_navHandle, 0xFF18181D);
    } else {
      winhx_set_acrylic(g_navHandle, 0xFF18181E, 0.84, 1);
    }
  }
}

void winhx_set_font(int id, const char* fontFamilyUtf8, double size, int bold) {
  FontFamily ff(toHstr(fontFamilyUtf8));
  FontWeight fw = bold ? FontWeights::SemiBold() : FontWeights::Normal();
  if (auto tb = getObj<TextBlock>(id)) {
    if (fontFamilyUtf8 && fontFamilyUtf8[0]) tb.FontFamily(ff);
    if (size > 0) tb.FontSize(size);
    tb.FontWeight(fw);
    return;
  }
  if (auto ctrl = getObj<Control>(id)) {
    if (fontFamilyUtf8 && fontFamilyUtf8[0]) ctrl.FontFamily(ff);
    if (size > 0) ctrl.FontSize(size);
    ctrl.FontWeight(fw);
  }
}

void winhx_set_foreground(int id, unsigned int argb) {
  auto brush = makeBrush(argb);
  if (auto tb = getObj<TextBlock>(id)) { tb.Foreground(brush); return; }
  if (auto ctrl = getObj<Control>(id)) { ctrl.Foreground(brush); return; }
}

void winhx_set_background(int id, unsigned int argb) {
  if (auto btn = getObj<Button>(id)) { applyAutoButtonColor(btn, argb, false, 0); return; }
  auto brush = makeBrush(argb);
  if (auto p = getObj<Panel>(id)) { p.Background(brush); return; }
  if (auto b = getObj<Border>(id)) { b.Background(brush); return; }
  if (auto ctrl = getObj<Control>(id)) { ctrl.Background(brush); return; }
}

void winhx_set_button_color(int id, unsigned int bgArgb, int hasFg, unsigned int fgArgb) {
  if (auto btn = getObj<Button>(id)) {
    applyAutoButtonColor(btn, bgArgb, hasFg != 0, fgArgb);
  }
}

void winhx_set_acrylic(int id, unsigned int tintArgb, double tintOpacity, int hostBackdrop) {
  Brush b = makeAcrylicBrush(tintArgb, tintOpacity, hostBackdrop != 0);
  if (auto p = getObj<Panel>(id)) { p.Background(b); return; }
  if (auto br = getObj<Border>(id)) { br.Background(b); return; }
  if (auto ctrl = getObj<Control>(id)) { ctrl.Background(b); return; }
}

void winhx_set_opacity(int id, double alpha01) {
  if (auto elem = getObj<UIElement>(id)) elem.Opacity(alpha01);
}

void winhx_set_border_style(int id, unsigned int borderArgb, double thickness, double cornerRadius) {
  if (auto b = getObj<Border>(id)) {
    b.BorderBrush(makeBrush(borderArgb));
    b.BorderThickness(Thickness{ thickness, thickness, thickness, thickness });
    b.CornerRadius(CornerRadius{ cornerRadius, cornerRadius, cornerRadius, cornerRadius });
  }
}

void winhx_set_padding(int id, double l, double t, double r, double b) {
  Thickness th{ l, t, r, b };
  if (auto br = getObj<Border>(id)) { br.Padding(th); return; }
  if (auto ctrl = getObj<Control>(id)) { ctrl.Padding(th); return; }
}

void winhx_set_margin(int id, double l, double t, double r, double b) {
  if (auto fe = getObj<FrameworkElement>(id)) fe.Margin(Thickness{ l, t, r, b });
}

void winhx_set_size(int id, double w, double h) {
  if (auto fe = getObj<FrameworkElement>(id)) {
    if (w >= 0) fe.Width(w);
    if (h >= 0) fe.Height(h);
  }
}

void winhx_set_alignment(int id, int hAlign, int vAlign) {
  if (auto fe = getObj<FrameworkElement>(id)) {
    fe.HorizontalAlignment(static_cast<HorizontalAlignment>(hAlign));
    fe.VerticalAlignment(static_cast<VerticalAlignment>(vAlign));
  }
}

void winhx_set_visible(int id, int visible) {
  if (auto elem = getObj<UIElement>(id)) elem.Visibility(visible ? Visibility::Visible : Visibility::Collapsed);
}

void winhx_set_enabled(int id, int enabled) {
  if (auto ctrl = getObj<Control>(id)) ctrl.IsEnabled(enabled != 0);
}
