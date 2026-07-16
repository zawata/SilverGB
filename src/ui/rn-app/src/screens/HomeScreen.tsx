import React from 'react';
import {StyleSheet, View} from 'react-native';
import {Button, Text, useTheme} from 'react-native-paper';
import {useSafeAreaInsets} from 'react-native-safe-area-context';
import type {NativeStackScreenProps} from '@react-navigation/native-stack';

import type {RootStackParamList} from '../../App';

type Props = NativeStackScreenProps<RootStackParamList, 'Home'>;

export default function HomeScreen({navigation}: Props) {
  const insets = useSafeAreaInsets();
  const theme = useTheme();
  const hasLoadedRom = false; // TODO: derive from session state once wired up

  return (
    <View
      style={[
        styles.root,
        {
          paddingTop: insets.top + 32,
          paddingBottom: insets.bottom + 16,
          paddingLeft: insets.left + 24,
          paddingRight: insets.right + 24,
        },
      ]}>
      <View style={styles.logoBlock}>
        <Text variant="displayLarge" style={[styles.logo, {color: theme.colors.primary}]}>
          SilverGB
        </Text>
        <Text variant="titleMedium" style={{color: theme.colors.onSurfaceVariant}}>
          Game Boy / GBA emulator
        </Text>
      </View>

      <View style={styles.actions}>
        <Button
          mode="contained"
          icon="folder-open-outline"
          contentStyle={styles.actionContent}
          onPress={() => navigation.navigate('FilePicker')}>
          Open ROM
        </Button>
        <Button
          mode="contained-tonal"
          icon="play"
          contentStyle={styles.actionContent}
          disabled={!hasLoadedRom}
          onPress={() => {
            /* TODO: resume current emulation session */
          }}>
          Resume
        </Button>
        <Button
          mode="outlined"
          icon="cog-outline"
          contentStyle={styles.actionContent}
          onPress={() => navigation.navigate('Settings')}>
          Settings
        </Button>
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  root: {flex: 1, alignItems: 'stretch'},
  logoBlock: {alignItems: 'center', marginTop: 48, marginBottom: 64, gap: 8},
  logo: {fontWeight: '700', letterSpacing: 1},
  actions: {gap: 16, alignSelf: 'stretch', maxWidth: 480, width: '100%', marginHorizontal: 'auto'},
  actionContent: {paddingVertical: 8},
});
