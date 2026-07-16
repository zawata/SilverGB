import type {TurboModule} from 'react-native';
import {TurboModuleRegistry} from 'react-native';

export interface Spec extends TurboModule {
  /**
   * One-time installer. Binds a JSI HostObject named `__SilverGBCore` to the
   * global JS scope so subsequent calls bypass the bridge entirely.
   * Returns true if installation succeeded.
   */
  install(): boolean;

  /** Bitmask of held buttons. Layout matches GB joypad register convention. */
  setInput(buttonMask: number): void;
}

export default TurboModuleRegistry.getEnforcing<Spec>('CoreLogicModule');
