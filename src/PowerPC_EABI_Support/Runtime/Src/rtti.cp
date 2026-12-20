/* Metrowerks PowerPC EABI C++ runtime RTTI support (__dynamic_cast and std::bad_cast; file name
 * inferred from the runtime library layout). */
#include <exception>

namespace std {

/* Kept local to the runtime unit rather than <typeinfo> so including <typeinfo> in exception-enabled
 * game units does not shift their compiler-generated local symbol numbers. */
class bad_cast : public exception {
  public:
    bad_cast() {}
    virtual ~bad_cast() {}
    virtual const char *what() const {
        return "bad_cast";
    }
};

class bad_typeid : public exception {
  public:
    bad_typeid() {}
    virtual ~bad_typeid() {}
    virtual const char *what() const {
        return "bad_typeid";
    }
};

} // namespace std

struct type_info_base_list;

struct type_info_struct {
    const char *tname;
    type_info_base_list *baselist;
};

struct type_info_base_list {
    type_info_struct *basetype;
    long offset;
};

struct type_info_ambighead {
    type_info_struct *basetype;
    long offset;
    long bases;
};

struct RTTIVTableHeader {
    type_info_struct *typeInfo;
    long offset;
};

static inline int type_name_compare(const char *a, const char *b) {
    for (; *a == *b; a++, b++) {
        if (*a == 0) {
            return 0;
        }
    }
    /* Matching workaround: cast away const to unsigned char * so MWCC reloads the differing bytes
     * instead of reusing the loop's lbz registers (with const unsigned char *, 8 of the 16 lbz
     * instructions in __dynamic_cast are CSE-eliminated). Revisit if a different flag or loop form
     * emits the reloads with const preserved. */
    return *(unsigned char *)a - *(unsigned char *)b;
}

static type_info_struct unknown_type = {"???", 0};

/* Unused in this game and stripped by the linker; defining it before __dynamic_cast matches the
 * original runtime unit and emits std::exception's RTTI name string before std::bad_cast's. */
extern "C" void *__get_typeid(void *obj, long offset) {
    if (obj == 0) {
        throw std::bad_typeid();
    }

    RTTIVTableHeader *vthead =
        *reinterpret_cast<RTTIVTableHeader **>(static_cast<char *>(obj) + offset);
    if (vthead->typeInfo != 0) {
        return vthead->typeInfo;
    }
    return &unknown_type;
}

extern "C" void *__dynamic_cast(void *obj, int voffset, type_info_struct *typeinfo,
                                type_info_struct *subtypeinfo, short isref) {
    if (obj == 0) {
        return 0;
    }

    RTTIVTableHeader *vthead =
        *reinterpret_cast<RTTIVTableHeader **>(static_cast<char *>(obj) + voffset);
    long offset;
    if (vthead->typeInfo == 0) {
        goto fail;
    }

    offset = vthead->offset;
    obj = static_cast<char *>(obj) + offset;
    if (typeinfo != 0) {
        {
            const char *tname = typeinfo->tname;
            if (type_name_compare(vthead->typeInfo->tname, tname) == 0) {
                return obj;
            }

            type_info_base_list *list = vthead->typeInfo->baselist;
            if (list != 0) {
                for (; list->basetype != 0; list++) {
                    if (list->offset & 0x80000000) {
                        long loffset = list->offset & 0x7FFFFFFF;
                        long bases = reinterpret_cast<type_info_ambighead *>(list)->bases;
                        if (offset + loffset == 0 &&
                            type_name_compare(list->basetype->tname, tname) == 0) {
                            type_info_base_list *sublist = reinterpret_cast<type_info_base_list *>(
                                reinterpret_cast<type_info_ambighead *>(list) + 1);
                            for (long i = 0; i < bases; i++, sublist++) {
                                if (offset + sublist->offset == 0 &&
                                    type_name_compare(sublist->basetype->tname,
                                                      subtypeinfo->tname) == 0) {
                                    return static_cast<char *>(obj) + sublist->offset;
                                }
                            }
                            break;
                        }
                        list = reinterpret_cast<type_info_base_list *>(
                            reinterpret_cast<type_info_ambighead *>(list) + 1);
                        list += bases - 1;
                    } else {
                        if (type_name_compare(list->basetype->tname, tname) == 0) {
                            return static_cast<char *>(obj) + list->offset;
                        }
                    }
                }
            }
        }
    fail:
        if (isref) {
            throw std::bad_cast();
        }
        return 0;
    }

    return obj;
}
