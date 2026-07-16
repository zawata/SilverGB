import React, {useCallback, useEffect, useState} from 'react';
import {ScrollView, StyleSheet, View} from 'react-native';
import {Divider, List, Snackbar, Switch, Text} from 'react-native-paper';
import {useSafeAreaInsets} from 'react-native-safe-area-context';

import RomLibrary from '../specs/NativeRomLibrary';

type ThemeMode = 'system' | 'light' | 'dark';

export default function SettingsScreen() {
  const insets = useSafeAreaInsets();
  const [useDynamicColor, setUseDynamicColor] = useState(true);
  const [themeMode, setThemeMode] = useState<ThemeMode>('system');
  const [intScale, setIntScale] = useState(true);
  const [showFps, setShowFps] = useState(false);
  const [folder, setFolder] = useState<string | null>(null);
  const [toast, setToast] = useState<string | null>(null);

  const refreshFolder = useCallback(async () => {
    try {
      const name = await RomLibrary.getRomFolderName();
      setFolder(name && name.length > 0 ? name : null);
    } catch (e) {
      setToast(`Could not read folder: ${String(e)}`);
    }
  }, []);

  useEffect(() => {
    refreshFolder();
  }, [refreshFolder]);

  const onChooseFolder = useCallback(async () => {
    try {
      const result = (await RomLibrary.chooseRomFolder()) as
        | {cancelled: true}
        | {uri: string; displayName: string};
      if (!('cancelled' in result)) {
        setFolder(result.displayName);
      }
    } catch (e) {
      setToast(`Folder selection failed: ${String(e)}`);
    }
  }, []);

  const onClearFolder = useCallback(async () => {
    try {
      await RomLibrary.clearRomFolder();
      setFolder(null);
    } catch (e) {
      setToast(`Could not forget folder: ${String(e)}`);
    }
  }, []);

  return (
    <ScrollView
      style={styles.root}
      contentContainerStyle={{paddingBottom: insets.bottom + 16}}>
      <List.Section>
        <List.Subheader>Library</List.Subheader>
        <List.Item
          title="ROM folder"
          description={folder ?? 'Not set'}
          left={props => <List.Icon {...props} icon="folder-outline" />}
          onPress={onChooseFolder}
        />
        {folder != null && (
          <>
            <Divider />
            <List.Item
              title="Forget folder"
              description="Revoke access and clear saved location"
              left={props => <List.Icon {...props} icon="folder-remove-outline" />}
              onPress={onClearFolder}
            />
          </>
        )}
      </List.Section>

      <List.Section>
        <List.Subheader>Appearance</List.Subheader>
        <List.Item
          title="Material You"
          description="Use system wallpaper colors"
          left={props => <List.Icon {...props} icon="palette-outline" />}
          right={() => (
            <Switch value={useDynamicColor} onValueChange={setUseDynamicColor} />
          )}
        />
        <Divider />
        <List.Item
          title="Theme"
          description={
            themeMode === 'system'
              ? 'Follow system'
              : themeMode === 'light'
                ? 'Light'
                : 'Dark'
          }
          left={props => (
            <List.Icon
              {...props}
              icon={
                themeMode === 'system'
                  ? 'theme-light-dark'
                  : themeMode === 'light'
                    ? 'white-balance-sunny'
                    : 'weather-night'
              }
            />
          )}
          onPress={() =>
            setThemeMode(prev =>
              prev === 'system' ? 'light' : prev === 'light' ? 'dark' : 'system',
            )
          }
        />
      </List.Section>

      <List.Section>
        <List.Subheader>Display</List.Subheader>
        <List.Item
          title="Integer scale"
          description="Snap to nearest whole multiple"
          left={props => <List.Icon {...props} icon="resize" />}
          right={() => <Switch value={intScale} onValueChange={setIntScale} />}
        />
        <Divider />
        <List.Item
          title="Show FPS overlay"
          left={props => <List.Icon {...props} icon="speedometer" />}
          right={() => <Switch value={showFps} onValueChange={setShowFps} />}
        />
      </List.Section>

      <List.Section>
        <List.Subheader>About</List.Subheader>
        <List.Item
          title="Version"
          description="0.1.0 (stub)"
          left={props => <List.Icon {...props} icon="information-outline" />}
        />
        <Divider />
        <List.Item
          title="Source"
          description="github.com/zawata/silvergb"
          left={props => <List.Icon {...props} icon="github" />}
        />
      </List.Section>

      <View style={styles.footer}>
        <Text variant="bodySmall">
          Settings (other than ROM folder) are not persisted yet.
        </Text>
      </View>

      <Snackbar
        visible={toast != null}
        onDismiss={() => setToast(null)}
        duration={3000}>
        {toast ?? ''}
      </Snackbar>
    </ScrollView>
  );
}

const styles = StyleSheet.create({
  root: {flex: 1},
  footer: {padding: 24, alignItems: 'center'},
});
