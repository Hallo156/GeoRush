"""Reader for Java object streams that hold only primitive int arrays.

The original GeoRush stored its data with ObjectOutputStream.writeObject on
int[], int[][], int[][][] and int[][][][]. This reads exactly that subset and
fails loudly on anything else.
"""
import struct

TC_NULL, TC_REFERENCE, TC_CLASSDESC, TC_ARRAY, TC_ENDBLOCKDATA = 0x70, 0x71, 0x72, 0x75, 0x78
BASE_HANDLE = 0x7E0000


class SerError(ValueError):
    pass


class _Reader:
    def __init__(self, data):
        self.d, self.p, self.handles = data, 0, []

    def take(self, n):
        if self.p + n > len(self.d):
            raise SerError(f"unexpected end at byte {self.p}")
        b = self.d[self.p:self.p + n]
        self.p += n
        return b

    def u8(self):
        return self.take(1)[0]

    def u16(self):
        return struct.unpack(">H", self.take(2))[0]

    def i32(self):
        return struct.unpack(">i", self.take(4))[0]

    def class_desc(self):
        tag = self.u8()
        if tag == TC_NULL:
            return None
        if tag == TC_REFERENCE:
            return self.handles[self.i32() - BASE_HANDLE]
        if tag != TC_CLASSDESC:
            raise SerError(f"expected class descriptor, got 0x{tag:02x} at {self.p - 1}")
        name = self.take(self.u16()).decode("utf-8")
        self.take(8)  # serialVersionUID
        self.handles.append(name)
        self.u8()  # flags
        if self.u16() != 0:
            raise SerError(f"class {name} has fields; only primitive arrays are supported")
        if self.u8() != TC_ENDBLOCKDATA:
            raise SerError(f"class {name}: annotations are not supported")
        if self.class_desc() is not None:
            raise SerError(f"class {name}: superclass not supported")
        return name

    def obj(self):
        tag = self.u8()
        if tag == TC_NULL:
            return None
        if tag == TC_REFERENCE:
            return self.handles[self.i32() - BASE_HANDLE]
        if tag != TC_ARRAY:
            raise SerError(f"expected array, got 0x{tag:02x} at {self.p - 1}")
        name = self.class_desc()
        slot = len(self.handles)
        self.handles.append(None)
        n = self.i32()
        if name == "[I":
            arr = list(struct.unpack(f">{n}i", self.take(4 * n)))
        elif name.startswith("[[") and name.endswith("I") and set(name[:-1]) == {"["}:
            arr = [self.obj() for _ in range(n)]
        else:
            raise SerError(f"unsupported array type {name}")
        self.handles[slot] = arr
        return arr


def read_ser(path):
    with open(path, "rb") as f:
        data = f.read()
    if data[:4] != b"\xac\xed\x00\x05":
        raise SerError(f"{path}: not a Java object stream")
    r = _Reader(data)
    r.p = 4
    value = r.obj()
    if r.p != len(data):
        raise SerError(f"{path}: {len(data) - r.p} trailing bytes")
    return value
