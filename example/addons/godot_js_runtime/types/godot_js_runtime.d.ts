// TypeScript ambient type declarations for Godot JS Runtime (QuickJS-NG GDExtension)

declare const console: {
  log(...args: unknown[]): void;
  info(...args: unknown[]): void;
  warn(...args: unknown[]): void;
  error(...args: unknown[]): void;
};

declare function setTimeout(callback: (...args: any[]) => void, delayMs?: number, ...args: any[]): number;
declare function clearTimeout(id: number): void;
declare function setInterval(callback: (...args: any[]) => void, delayMs?: number, ...args: any[]): number;
declare function clearInterval(id: number): void;

/** Host-supplied native Variant. Each operation requires a GDScript grant. */
interface GodotValue {
  get_type_name(): string;
  call(method: string, ...args: unknown[]): unknown;
  get(member: string): unknown;
  set(member: string, value: unknown): void;
  get_at(index: number): unknown;
  set_at(index: number, value: unknown): void;
}

declare class Vector2 {
  x: number;
  y: number;
  constructor();
  constructor(v: Vector2);
  constructor(s: number);
  constructor(x: number, y: number);
  add(rhs: Vector2): Vector2;
  sub(rhs: Vector2): Vector2;
  mul(rhs: Vector2 | number): Vector2;
  div(rhs: Vector2 | number): Vector2;
  negate(): Vector2;
  equals(rhs: Vector2): boolean;
  clone(): Vector2;
  length(): number;
  length_squared(): number;
  normalized(): Vector2;
  dot(rhs: Vector2): number;
  distance_to(rhs: Vector2): number;
  lerp(to: Vector2, weight: number): Vector2;
  toString(): string;
}

declare class Vector2i {
  x: number;
  y: number;
  constructor();
  constructor(v: Vector2i);
  constructor(s: number);
  constructor(x: number, y: number);
  add(rhs: Vector2i): Vector2i;
  sub(rhs: Vector2i): Vector2i;
  mul(rhs: Vector2i | number): Vector2i;
  equals(rhs: Vector2i): boolean;
  clone(): Vector2i;
  length(): number;
  toString(): string;
}

declare class Vector3 {
  x: number;
  y: number;
  z: number;
  constructor();
  constructor(v: Vector3);
  constructor(s: number);
  constructor(x: number, y: number, z: number);
  add(rhs: Vector3): Vector3;
  sub(rhs: Vector3): Vector3;
  mul(rhs: Vector3 | number): Vector3;
  div(rhs: Vector3 | number): Vector3;
  negate(): Vector3;
  equals(rhs: Vector3): boolean;
  clone(): Vector3;
  length(): number;
  length_squared(): number;
  normalized(): Vector3;
  dot(rhs: Vector3): number;
  cross(rhs: Vector3): Vector3;
  distance_to(rhs: Vector3): number;
  lerp(to: Vector3, weight: number): Vector3;
  toString(): string;
}

declare class Vector3i {
  x: number;
  y: number;
  z: number;
  constructor();
  constructor(v: Vector3i);
  constructor(s: number);
  constructor(x: number, y: number, z: number);
  add(rhs: Vector3i): Vector3i;
  sub(rhs: Vector3i): Vector3i;
  equals(rhs: Vector3i): boolean;
  clone(): Vector3i;
  toString(): string;
}

declare class Vector4 {
  x: number;
  y: number;
  z: number;
  w: number;
  constructor();
  constructor(v: Vector4);
  constructor(s: number);
  constructor(x: number, y: number, z: number, w: number);
  add(rhs: Vector4): Vector4;
  sub(rhs: Vector4): Vector4;
  dot(rhs: Vector4): number;
  normalized(): Vector4;
  length(): number;
  lerp(to: Vector4, weight: number): Vector4;
  equals(rhs: Vector4): boolean;
  clone(): Vector4;
}

declare class Vector4i {
  x: number;
  y: number;
  z: number;
  w: number;
  constructor();
  constructor(v: Vector4i);
  constructor(s: number);
  constructor(x: number, y: number, z: number, w: number);
  add(rhs: Vector4i): Vector4i;
  equals(rhs: Vector4i): boolean;
}

declare class Color {
  r: number;
  g: number;
  b: number;
  a: number;
  constructor();
  constructor(c: Color);
  constructor(html: string);
  constructor(c: Color, alpha: number);
  constructor(r: number, g: number, b: number, a?: number);
  add(rhs: Color): Color;
  sub(rhs: Color): Color;
  mul(rhs: Color | number): Color;
  equals(rhs: Color): boolean;
  clone(): Color;
  lerp(to: Color, weight: number): Color;
  to_html(withAlpha?: boolean): string;
  toString(): string;
}

declare class Rect2 {
  position: Vector2;
  size: Vector2;
  constructor();
  constructor(r: Rect2);
  constructor(position: Vector2, size: Vector2);
  constructor(x: number, y: number, width: number, height: number);
  get_area(): number;
  has_point(point: Vector2): boolean;
  intersects(other: Rect2): boolean;
  merge(other: Rect2): Rect2;
  grow(amount: number): Rect2;
  equals(other: Rect2): boolean;
}

declare class Rect2i {
  position: Vector2i;
  size: Vector2i;
  constructor();
  constructor(r: Rect2i);
  constructor(position: Vector2i, size: Vector2i);
  constructor(x: number, y: number, width: number, height: number);
  get_area(): number;
  has_point(point: Vector2i): boolean;
  equals(other: Rect2i): boolean;
}

declare class Quaternion {
  x: number;
  y: number;
  z: number;
  w: number;
  constructor();
  constructor(q: Quaternion);
  constructor(basis: Basis);
  constructor(axis: Vector3, angle: number);
  constructor(x: number, y: number, z: number, w: number);
  mul(rhs: Quaternion): Quaternion;
  mul(rhs: Vector3): Vector3;
  inverse(): Quaternion;
  normalized(): Quaternion;
  slerp(to: Quaternion, weight: number): Quaternion;
  get_euler(): Vector3;
  equals(other: Quaternion): boolean;
}

declare class Basis {
  x: Vector3;
  y: Vector3;
  z: Vector3;
  constructor();
  constructor(b: Basis);
  constructor(q: Quaternion);
  constructor(axis: Vector3, angle: number);
  constructor(x: Vector3, y: Vector3, z: Vector3);
  inverse(): Basis;
  transposed(): Basis;
  determinant(): number;
  get_scale(): Vector3;
  xform(v: Vector3): Vector3;
}

declare class Transform2D {
  x: Vector2;
  y: Vector2;
  origin: Vector2;
  constructor();
  constructor(t: Transform2D);
  constructor(rotation: number, position: Vector2);
  constructor(x: Vector2, y: Vector2, origin: Vector2);
  translated(offset: Vector2): Transform2D;
  rotated(angle: number): Transform2D;
  xform(v: Vector2): Vector2;
  get_rotation(): number;
  affine_inverse(): Transform2D;
}

declare class Transform3D {
  basis: Basis;
  origin: Vector3;
  constructor();
  constructor(t: Transform3D);
  constructor(basis: Basis, origin: Vector3);
  translated(offset: Vector3): Transform3D;
  xform(v: Vector3): Vector3;
  affine_inverse(): Transform3D;
}

declare class Plane {
  normal: Vector3;
  d: number;
  constructor();
  constructor(p: Plane);
  constructor(normal: Vector3, d: number);
  constructor(a: number, b: number, c: number, d: number);
  distance_to(point: Vector3): number;
  normalized(): Plane;
}

declare class AABB {
  position: Vector3;
  size: Vector3;
  constructor();
  constructor(a: AABB);
  constructor(position: Vector3, size: Vector3);
  get_volume(): number;
  has_point(point: Vector3): boolean;
  intersects(other: AABB): boolean;
  merge(other: AABB): AABB;
}
