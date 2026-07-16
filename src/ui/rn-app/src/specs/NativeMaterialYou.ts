import type {TurboModule} from 'react-native';
import {TurboModuleRegistry} from 'react-native';

export interface Spec extends TurboModule {
  /** Resolves to `{ light: {...}, dark: {...} }` of MD3 color tokens (hex strings). */
  getTheme(): Promise<Object>;

  // RN bookkeeping for NativeEventEmitter.
  addListener(eventName: string): void;
  removeListeners(count: number): void;
}

export default TurboModuleRegistry.getEnforcing<Spec>('MaterialYouModule');
