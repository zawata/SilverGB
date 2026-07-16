import {useEffect, useMemo, useState} from 'react';
import {NativeEventEmitter, NativeModules, Platform} from 'react-native';
import {
  MD3DarkTheme,
  MD3LightTheme,
  type MD3Theme,
} from 'react-native-paper';

import NativeMaterialYou from '../specs/NativeMaterialYou';

type DynamicPalette = {
  primary: string;
  onPrimary: string;
  primaryContainer: string;
  onPrimaryContainer: string;
  secondary: string;
  onSecondary: string;
  secondaryContainer: string;
  onSecondaryContainer: string;
  tertiary: string;
  onTertiary: string;
  tertiaryContainer: string;
  onTertiaryContainer: string;
  background: string;
  onBackground: string;
  surface: string;
  onSurface: string;
  surfaceVariant: string;
  onSurfaceVariant: string;
  outline: string;
  outlineVariant: string;
};

type MaterialYouSnapshot = {
  light: DynamicPalette;
  dark: DynamicPalette;
};

const emitter =
  Platform.OS === 'android' && NativeModules.MaterialYouModule
    ? new NativeEventEmitter(NativeModules.MaterialYouModule)
    : null;

function applyPalette(base: MD3Theme, palette: DynamicPalette): MD3Theme {
  return {
    ...base,
    colors: {
      ...base.colors,
      ...palette,
    },
  };
}

export function useMaterialYouTheme(dark: boolean): MD3Theme {
  const base = dark ? MD3DarkTheme : MD3LightTheme;
  const [snapshot, setSnapshot] = useState<MaterialYouSnapshot | null>(null);

  useEffect(() => {
    let cancelled = false;
    NativeMaterialYou.getTheme()
      .then(s => {
        if (!cancelled) setSnapshot(s as MaterialYouSnapshot);
      })
      .catch(() => {});

    const sub = emitter?.addListener('MaterialYouChanged', s => {
      setSnapshot(s as MaterialYouSnapshot);
    });
    return () => {
      cancelled = true;
      sub?.remove();
    };
  }, []);

  return useMemo(() => {
    if (!snapshot) return base;
    return applyPalette(base, dark ? snapshot.dark : snapshot.light);
  }, [base, dark, snapshot]);
}
