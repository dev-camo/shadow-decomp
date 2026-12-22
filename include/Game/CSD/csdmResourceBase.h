#ifndef GAME_CSD_CSDMRESOURCEBASE_H
#define GAME_CSD_CSDMRESOURCEBASE_H

#include "Game/CSD/csdRCObject.h"
#include "layout_check.h"

namespace Chao {
namespace CSD {

/* A handle of a resource: a counted reference to the block that holds the resource's data, and the
 * data's address. The game's RTTI names CResourceBase<Project>. That the other handles are
 * instances of the same template is inferred: their functions are the same but for the type of the
 * data, every handle's copies of them follow the first function that uses them, as those of inline
 * functions do, and the Xbox version has them among its template instances. */
template <class T> class CResourceBase {
  public:
    CResourceBase() {
        Clear();
    }
    virtual ~CResourceBase() {
        m_data = NULL;
    }
    /* Assigns the other handle's counted reference, then copies its data address. RCPtr's
     * assignment compares the held blocks and keeps this handle's holder when they are equal (USA
     * 0x80041640-0x8004164C), so two distinct holders of one block keep their own counts. */
    virtual void Copy(const CResourceBase &other) {
        m_ref = other.m_ref;
        m_data = other.m_data;
    }

    /* Drops the reference and the data address (name inferred). */
    void Clear() {
        m_ref.Reset(NULL);
        m_data = NULL;
    }

    /* Takes the data and the reference that counts its block (name inferred). */
    void Attach(T *data, const RCPtr<unsigned char> &ref) {
        Clear();
        m_ref = ref;
        m_data = data;
    }

    /* Takes the data and the block that holds it, to be released as release selects. */
    template <class Release> void Attach(T *data, unsigned char *block, Release release) {
        m_ref.Reset(block, release);
        m_data = data;
    }

    /* The data, or null for an empty handle (name inferred). */
    T *GetData() const {
        return m_data;
    }

    /* 0x04 */ RCPtr<unsigned char> m_ref;
    /* 0x08 */ T *m_data;
};
CHECK_SIZEOF(Chao::CSD::CResourceBase<unsigned char>, 0xC);

} // namespace CSD
} // namespace Chao

#endif
