import type {TurboModule} from 'react-native';
import {TurboModuleRegistry} from 'react-native';

/**
 * SAF-based ROM library access. Two paths:
 *
 *   1. `chooseRomFolder` → user picks a folder once; URI is persisted via
 *      takePersistableUriPermission. `listRoms` then walks that tree.
 *
 *   2. `pickRomFileOneOff` → user picks a single file outside the persisted
 *      folder. URI is grant-once; we read it immediately.
 *
 * Codegen can't model `ArrayBuffer` returns, so binary load happens entirely
 * native-side via `loadRomByUri` (Kotlin reads bytes via ContentResolver,
 * forwards them to the C++ core via JNI).
 */
export interface Spec extends TurboModule {
  /**
   * Returns one of:
   *   { uri: string, displayName: string } on success
   *   { cancelled: true } if the user dismissed the picker
   */
  chooseRomFolder(): Promise<Object>;

  /** Display name of the persisted folder, or "" if none. */
  getRomFolderName(): Promise<string>;

  /** Releases persistable URI permission and forgets the saved folder. */
  clearRomFolder(): Promise<void>;

  /**
   * Returns `{ entries: [{uri, name, sizeBytes, kind}] }`.
   * `kind` is one of "gb" | "gbc" | "gba".
   */
  listRoms(): Promise<Object>;

  /**
   * Single-file SAF picker.
   * Returns `{uri, name, sizeBytes, kind}` or `{cancelled: true}`.
   */
  pickRomFileOneOff(): Promise<Object>;

  /**
   * Reads bytes from `uri` and loads them into the emulator core.
   * `mode`: 0 = auto, 1 = GB/GBC, 2 = GBA.
   */
  loadRomByUri(uri: string, mode: number): Promise<boolean>;

  // RN bookkeeping for NativeEventEmitter.
  addListener(eventName: string): void;
  removeListeners(count: number): void;
}

export default TurboModuleRegistry.getEnforcing<Spec>('RomLibraryModule');
