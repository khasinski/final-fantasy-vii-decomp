//! PSYQ=3.5
#include "libspu_private.h"

int _SpuMallocSeparateTo3(int blockIdx, unsigned addr, int size) {
    int offset;
    int blockAddr;
    int blockSize;
    int avail;
    int revSize;
    int a1 = addr;

    blockSize = _spu_memList[blockIdx].size;
    blockAddr = _spu_memList[blockIdx].addr;
    offset = a1 - (_spu_memList[blockIdx].addr & 0x0FFFFFFF);

    if (_spu_rev_reserve_wa == 0) {
        revSize = 0;
    } else {
        revSize = (0x10000 - _spu_rev_offsetaddr) << _spu_mem_mode_plus;
    }

    if (blockAddr & 0x40000000) {
        avail = (blockSize - offset) - revSize;
    } else {
        avail = blockSize - offset;
    }

    if (avail < size) {
        return -1;
    }

    if (blockAddr & 0x40000000) {
        if (offset > 0) {
            if ((_spu_AllocBlockNum - 2) < _spu_AllocLastNum) {
                return -1;
            }
            _spu_memList[_spu_AllocLastNum].size = offset;
            _spu_memList[_spu_AllocLastNum].addr &= 0x0FFFFFFF;
            _spu_memList[_spu_AllocLastNum].addr |= 0x80000000;
            _spu_AllocLastNum++;
            _spu_memList[_spu_AllocLastNum].addr = a1;
            _spu_memList[_spu_AllocLastNum].size = size;
        } else {
            if ((_spu_AllocBlockNum - 1) < _spu_AllocLastNum) {
                return -1;
            }
            _spu_memList[_spu_AllocLastNum].size = size;
            _spu_memList[_spu_AllocLastNum].addr &= 0x0FFFFFFF;
        }

        _spu_AllocLastNum++;
        _spu_memList[_spu_AllocLastNum].addr =
            (blockAddr & 0x0FFFFFFF) + offset + size;
        _spu_memList[_spu_AllocLastNum].addr |= 0x40000000;
        _spu_memList[_spu_AllocLastNum].size = (blockSize - offset) - size;
        _spu_gcSPU();
        return a1;
    }
    if (offset > 0) {
        if (avail == size) {
            if ((_spu_AllocBlockNum - 2) < _spu_AllocLastNum) {
                return -1;
            }
        } else {
            if ((_spu_AllocBlockNum - 1) < _spu_AllocLastNum) {
                return -1;
            }
        }
        _spu_memList[blockIdx].size = offset;
        {
            int lastAddr = _spu_memList[_spu_AllocLastNum].addr;
            int lastSize = _spu_memList[_spu_AllocLastNum].size;
            _spu_memList[_spu_AllocLastNum].addr = a1;
            _spu_memList[_spu_AllocLastNum].size = size;
            _spu_memList[_spu_AllocLastNum + 1].addr = lastAddr;
            _spu_memList[_spu_AllocLastNum + 1].size = lastSize;
            _spu_AllocLastNum++;
            if (avail >= size) {
                unsigned swapAddr = _spu_memList[_spu_AllocLastNum].addr;
                unsigned swapSize = _spu_memList[_spu_AllocLastNum].size;
                _spu_memList[_spu_AllocLastNum].addr =
                    (blockAddr & 0x0FFFFFFF) + offset + size;
                _spu_memList[_spu_AllocLastNum].addr |= 0x80000000;
                _spu_memList[_spu_AllocLastNum].size = avail - size;
                _spu_memList[_spu_AllocLastNum + 1].addr = swapAddr;
                _spu_memList[_spu_AllocLastNum + 1].size = swapSize;
                _spu_AllocLastNum++;
            }

            _spu_gcSPU();
            return a1;
        }
    } else {
        if ((size < avail) && ((_spu_AllocBlockNum - 1) < _spu_AllocLastNum)) {
            return -1;
        }

        _spu_memList[blockIdx].size = size;
        _spu_memList[blockIdx].addr &= 0x0FFFFFFF;
        if (size < avail) {
            unsigned swapAddr = _spu_memList[_spu_AllocLastNum].addr;
            unsigned swapSize = _spu_memList[_spu_AllocLastNum].size;

            _spu_memList[_spu_AllocLastNum].addr =
                (blockAddr & 0x0FFFFFFF) + size;
            _spu_memList[_spu_AllocLastNum].addr |= 0x80000000;
            _spu_memList[_spu_AllocLastNum].size = avail - size;
            _spu_memList[_spu_AllocLastNum + 1].addr = swapAddr;
            _spu_memList[_spu_AllocLastNum + 1].size = swapSize;
            _spu_AllocLastNum++;
        }

        _spu_gcSPU();
        return a1;
    }

    return -1;
}

long SpuMallocWithStartAddr(unsigned long _addr, long size) {
    int remaining;
    int addr;
    int revSize;
    int i;

    if (_spu_rev_reserve_wa == 0) {
        revSize = 0;
    } else {
        revSize = (0x10000 - _spu_rev_offsetaddr) << _spu_mem_mode_plus;
    }

    size += (size & ~_spu_mem_mode_unitM) ? _spu_mem_mode_unitM : 0;
    size >>= _spu_mem_mode_plus;
    size <<= _spu_mem_mode_plus;

    addr = _addr;
    addr += (addr & ~_spu_mem_mode_unitM) ? _spu_mem_mode_unitM : 0;
    addr >>= _spu_mem_mode_plus;
    addr <<= _spu_mem_mode_plus;

    if (addr < 0x1010) {
        return -1;
    }

    if (addr + size > (0x10000 << _spu_mem_mode_plus) - revSize) {
        return -1;
    }

    if (_spu_memList[0].addr & 0x40000000) {
        remaining = _spu_memList[0].size - (addr - 0x1010) - size;
        if ((addr - 0x1010) > 0) {
            if ((_spu_AllocBlockNum - 2) < _spu_AllocLastNum) {
                return -1;
            }
            _spu_memList[0].addr = 0x80001010;
            _spu_memList[0].size = addr - 0x1010;

            _spu_memList[1].addr = addr;
            _spu_memList[1].size = size;

            _spu_memList[2].addr = (addr + size) | 0x40000000;
            _spu_memList[2].size = remaining;

            _spu_AllocLastNum = 2;
        } else {
            if ((_spu_AllocBlockNum - 1) < _spu_AllocLastNum) {
                return -1;
            }
            _spu_memList[0].addr = addr;
            _spu_memList[0].size = size;

            _spu_memList[1].addr = (addr + size) | 0x40000000;
            _spu_memList[1].size = remaining;

            _spu_AllocLastNum = 1;
        }
        _spu_gcSPU();
        return addr;
    }

    _spu_gcSPU();
    for (i = 0;;) {
        if (_spu_memList[i].addr & 0x80000000) {
            if (addr >= (_spu_memList[i].addr & 0x0FFFFFFF)) {
                if (addr >= (_spu_memList[i].addr & 0x0FFFFFFF) +
                                _spu_memList[i].size) {
                    if (!(_spu_memList[i + 1].addr & 0x40000000)) {
                        i++;
                        continue;
                    }
                }
                remaining = _spu_memList[i].size -
                            (addr - (_spu_memList[i].addr & 0x0FFFFFFF));
                if (remaining < size) {
                    i++;
                    continue;
                }
                addr = _SpuMallocSeparateTo3(i, addr, size);
                break;
            }
            remaining = _spu_memList[i].size;
            if (remaining < size) {
                i++;
                continue;
            }
            addr = _SpuMallocSeparateTo3(
                i, _spu_memList[i].addr & 0x0FFFFFFF, size);
            break;
        }
        if (!(_spu_memList[i].addr & 0x40000000)) {
            i++;
            continue;
        } else {
            remaining = _spu_memList[i].size - revSize;
            if (remaining < size) {
                return -1;
            }

            addr = _SpuMallocSeparateTo3(
                i, _spu_memList[i].addr & 0x0FFFFFFF, size);
            break;
        }
    }

    _spu_gcSPU();
    return addr;
}
