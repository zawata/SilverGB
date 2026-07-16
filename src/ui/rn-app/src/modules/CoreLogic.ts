import NativeCoreLogic from '../specs/NativeCoreLogic';

export const Button = {
  A: 1 << 0,
  B: 1 << 1,
  Select: 1 << 2,
  Start: 1 << 3,
  Right: 1 << 4,
  Left: 1 << 5,
  Up: 1 << 6,
  Down: 1 << 7,
} as const;

export type CartridgeMode = 'auto' | 'gb' | 'gba';

const MODE_TO_INT: Record<CartridgeMode, number> = {auto: 0, gb: 1, gba: 2};

interface SilverGBCoreHostObject {
  runFrame(): ArrayBuffer;
  framebufferWidth(): number;
  framebufferHeight(): number;
  version(): string;
  loadRom(bytes: ArrayBuffer, mode: number): boolean;
}

declare global {
  // eslint-disable-next-line no-var
  var __SilverGBCore: SilverGBCoreHostObject | undefined;
}

let installed = false;

export function ensureInstalled(): SilverGBCoreHostObject {
  if (!installed) {
    if (!NativeCoreLogic.install()) {
      throw new Error('CoreLogicModule.install() returned false');
    }
    installed = true;
  }
  const host = globalThis.__SilverGBCore;
  if (!host) {
    throw new Error('JSI HostObject __SilverGBCore not bound after install()');
  }
  return host;
}

export function loadRom(bytes: ArrayBuffer, mode: CartridgeMode = 'auto'): boolean {
  return ensureInstalled().loadRom(bytes, MODE_TO_INT[mode]);
}

export function setInput(mask: number): void {
  NativeCoreLogic.setInput(mask);
}

export function runFrame(): ArrayBuffer {
  return ensureInstalled().runFrame();
}

export function framebufferDims(): {width: number; height: number} {
  const host = ensureInstalled();
  return {width: host.framebufferWidth(), height: host.framebufferHeight()};
}

export function coreVersion(): string {
  return ensureInstalled().version();
}
