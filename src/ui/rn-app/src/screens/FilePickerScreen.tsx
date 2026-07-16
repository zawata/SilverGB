import React, {useCallback, useEffect, useLayoutEffect, useMemo, useState} from 'react';
import {FlatList, StyleSheet, View} from 'react-native';
import {ActivityIndicator, Button, Divider, IconButton, List, Searchbar, Snackbar, Text} from 'react-native-paper';
import {useSafeAreaInsets} from 'react-native-safe-area-context';
import type {NativeStackScreenProps} from '@react-navigation/native-stack';

import type {RootStackParamList} from '../../App';
import RomLibrary from '../specs/NativeRomLibrary';

type Props = NativeStackScreenProps<RootStackParamList, 'FilePicker'>;

type RomEntry = {
  uri: string;
  name: string;
  sizeBytes: number;
  kind: 'gb' | 'gbc' | 'gba';
};

const KIND_LABEL: Record<RomEntry['kind'], string> = {
  gb: 'Game Boy',
  gbc: 'Game Boy Color',
  gba: 'Game Boy Advance',
};

const KIND_TO_MODE: Record<RomEntry['kind'], number> = {
  gb: 1,
  gbc: 1,
  gba: 2,
};

function formatSize(bytes: number): string {
  if (bytes < 1024) return `${bytes} B`;
  if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(1)} KB`;
  return `${(bytes / (1024 * 1024)).toFixed(1)} MB`;
}

export default function FilePickerScreen({navigation}: Props) {
  const insets = useSafeAreaInsets();
  const [query, setQuery] = useState('');
  const [folder, setFolder] = useState<string | null>(null);
  const [entries, setEntries] = useState<RomEntry[]>([]);
  const [loading, setLoading] = useState(true);
  const [busy, setBusy] = useState(false);
  const [toast, setToast] = useState<string | null>(null);

  const refresh = useCallback(async () => {
    setLoading(true);
    try {
      const name = await RomLibrary.getRomFolderName();
      setFolder(name && name.length > 0 ? name : null);
      if (name && name.length > 0) {
        const res = (await RomLibrary.listRoms()) as {entries: RomEntry[]};
        setEntries(res.entries ?? []);
      } else {
        setEntries([]);
      }
    } catch (e) {
      setToast(`Failed to load: ${String(e)}`);
    } finally {
      setLoading(false);
    }
  }, []);

  useEffect(() => {
    refresh();
  }, [refresh]);

  const onPickOneOff = useCallback(async () => {
    setBusy(true);
    try {
      const result = (await RomLibrary.pickRomFileOneOff()) as
        | {cancelled: true}
        | RomEntry;
      if ('cancelled' in result) return;
      const ok = await RomLibrary.loadRomByUri(
        result.uri,
        KIND_TO_MODE[result.kind] ?? 0,
      );
      if (ok) {
        setToast(`Loaded ${result.name}`);
        navigation.goBack();
      } else {
        setToast(`Could not load ${result.name}`);
      }
    } catch (e) {
      setToast(`Pick failed: ${String(e)}`);
    } finally {
      setBusy(false);
    }
  }, [navigation]);

  const onChooseFolder = useCallback(async () => {
    setBusy(true);
    try {
      const result = (await RomLibrary.chooseRomFolder()) as
        | {cancelled: true}
        | {uri: string; displayName: string};
      if (!('cancelled' in result)) {
        await refresh();
      }
    } catch (e) {
      setToast(`Folder selection failed: ${String(e)}`);
    } finally {
      setBusy(false);
    }
  }, [refresh]);

  useLayoutEffect(() => {
    navigation.setOptions({
      headerRight: () => (
        <IconButton
          icon="file-search-outline"
          accessibilityLabel="Pick a one-off ROM file"
          onPress={onPickOneOff}
          disabled={busy}
        />
      ),
    });
  }, [navigation, onPickOneOff, busy]);

  const filtered = useMemo(() => {
    if (!query.trim()) return entries;
    const q = query.toLowerCase();
    return entries.filter(r => r.name.toLowerCase().includes(q));
  }, [query, entries]);

  const onPick = useCallback(
    async (rom: RomEntry) => {
      setBusy(true);
      try {
        const ok = await RomLibrary.loadRomByUri(
          rom.uri,
          KIND_TO_MODE[rom.kind] ?? 0,
        );
        if (ok) {
          setToast(`Loaded ${rom.name}`);
          navigation.goBack();
        } else {
          setToast(`Could not load ${rom.name}`);
        }
      } catch (e) {
        setToast(`Load failed: ${String(e)}`);
      } finally {
        setBusy(false);
      }
    },
    [navigation],
  );

  return (
    <View style={[styles.root, {paddingBottom: insets.bottom}]}>
      {loading ? (
        <View style={styles.center}>
          <ActivityIndicator />
        </View>
      ) : folder == null ? (
        <View style={styles.empty}>
          <Text variant="titleMedium">No ROM folder selected</Text>
          <Text variant="bodyMedium" style={styles.emptyBody}>
            Pick a folder containing your .gb / .gbc / .gba files. The grant is
            persisted, so you only do this once.
          </Text>
          <Button
            mode="contained"
            icon="folder-plus-outline"
            onPress={onChooseFolder}
            disabled={busy}>
            Choose ROM folder
          </Button>
          <Button
            mode="text"
            icon="file-search-outline"
            onPress={onPickOneOff}
            disabled={busy}>
            Pick a one-off file
          </Button>
        </View>
      ) : (
        <>
          <Searchbar
            style={styles.search}
            placeholder="Search ROMs"
            value={query}
            onChangeText={setQuery}
          />
          <View style={styles.folderRow}>
            <Text variant="bodySmall" style={styles.folderText} numberOfLines={1}>
              {folder}
            </Text>
            <Button compact mode="text" onPress={onChooseFolder} disabled={busy}>
              Change
            </Button>
          </View>
          {filtered.length === 0 ? (
            <View style={styles.empty}>
              <Text variant="bodyLarge">No ROMs in this folder</Text>
              <Text variant="bodyMedium">
                Drop .gb / .gbc / .gba files in there, then pull to refresh.
              </Text>
            </View>
          ) : (
            <FlatList
              data={filtered}
              keyExtractor={item => item.uri}
              ItemSeparatorComponent={Divider}
              refreshing={loading}
              onRefresh={refresh}
              renderItem={({item}) => (
                <List.Item
                  title={item.name}
                  description={`${KIND_LABEL[item.kind]} • ${formatSize(item.sizeBytes)}`}
                  onPress={() => onPick(item)}
                  disabled={busy}
                />
              )}
            />
          )}
        </>
      )}
      <Snackbar
        visible={toast != null}
        onDismiss={() => setToast(null)}
        duration={3000}>
        {toast ?? ''}
      </Snackbar>
    </View>
  );
}

const styles = StyleSheet.create({
  root: {flex: 1},
  center: {flex: 1, alignItems: 'center', justifyContent: 'center'},
  search: {margin: 12},
  folderRow: {
    flexDirection: 'row',
    alignItems: 'center',
    paddingHorizontal: 16,
    paddingBottom: 8,
    gap: 8,
  },
  folderText: {flex: 1, opacity: 0.7},
  empty: {
    flex: 1,
    alignItems: 'center',
    justifyContent: 'center',
    gap: 12,
    padding: 24,
  },
  emptyBody: {textAlign: 'center', opacity: 0.7},
});
