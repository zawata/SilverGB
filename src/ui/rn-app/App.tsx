import React from 'react';
import {StatusBar, useColorScheme} from 'react-native';
import {SafeAreaProvider} from 'react-native-safe-area-context';
import {PaperProvider} from 'react-native-paper';
import {NavigationContainer} from '@react-navigation/native';
import {createNativeStackNavigator} from '@react-navigation/native-stack';

import {useMaterialYouTheme} from './src/theme/MaterialYouTheme';
import HomeScreen from './src/screens/HomeScreen';
import FilePickerScreen from './src/screens/FilePickerScreen';
import SettingsScreen from './src/screens/SettingsScreen';

export type RootStackParamList = {
  Home: undefined;
  FilePicker: undefined;
  Settings: undefined;
};

const Stack = createNativeStackNavigator<RootStackParamList>();

export default function App() {
  const scheme = useColorScheme();
  const theme = useMaterialYouTheme(scheme === 'dark');

  return (
    <SafeAreaProvider>
      <PaperProvider theme={theme}>
        <StatusBar
          translucent
          backgroundColor="transparent"
          barStyle={scheme === 'dark' ? 'light-content' : 'dark-content'}
        />
        <NavigationContainer
          theme={{
            dark: scheme === 'dark',
            colors: {
              primary: theme.colors.primary,
              background: theme.colors.background,
              card: theme.colors.elevation.level2,
              text: theme.colors.onBackground,
              border: theme.colors.outlineVariant,
              notification: theme.colors.error,
            },
            fonts: {
              regular: {fontFamily: 'sans-serif', fontWeight: '400'},
              medium: {fontFamily: 'sans-serif-medium', fontWeight: '500'},
              bold: {fontFamily: 'sans-serif', fontWeight: '700'},
              heavy: {fontFamily: 'sans-serif', fontWeight: '900'},
            },
          }}>
          <Stack.Navigator>
            <Stack.Screen
              name="Home"
              component={HomeScreen}
              options={{headerShown: false}}
            />
            <Stack.Screen
              name="FilePicker"
              component={FilePickerScreen}
              options={{title: 'Open ROM'}}
            />
            <Stack.Screen
              name="Settings"
              component={SettingsScreen}
              options={{title: 'Settings'}}
            />
          </Stack.Navigator>
        </NavigationContainer>
      </PaperProvider>
    </SafeAreaProvider>
  );
}
