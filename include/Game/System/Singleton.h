#ifndef GAME_SYSTEM_SINGLETON_H
#define GAME_SYSTEM_SINGLETON_H

namespace Sonicteam {
namespace System {

/* The class templates that give a class one instance, constructed on first use. Their names come
 * from RTTI: Effect::PJS::EffectManagerPJS lists
 * Sonicteam::System::Singleton<Effect::PJS::EffectManagerPJS,
 * Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS>> among its bases, and TCsdSystem
 * and Sonicteam::System::Diagnostics::DefaultDebugListener have type names of the same form. The
 * names of the members and the policy parameter are inferred.
 *
 * The game's code shows the same pair of functions for each such class: an accessor that stores the
 * result of a creating function in a static pointer the first time and returns the pointer, and a
 * creating function that constructs a function-local static object (registering its destructor when
 * it has one) and returns its address. Each accessor exists once, in the range of the first file
 * that calls it, and other units call it rather than expanding it. The E3 2005 prototype (G9SJ8P)
 * does expand two of them, the task manager's at 213 places and the player manager's
 * (PlayerManager) at 62, as a compiler can with functions defined in a header. The creating
 * function is part of the accessor for USA (GUPE8P) 0x80117514 and 0x80119178, whose classes have
 * out-of-line constructors. It is a function of its own for 0x80117578 (0x801175AC), 0x800CB69C
 * (0x800CB6D0), 0x801294D0 (0x80129504) and the effect manager (0x800A3224), whose constructors are
 * inline, and for the resource manager (0x80012308), whose accessor is in the file that defines the
 * constructor. In SavePoint.cpp's .sbss the guard and the object of each creating function sit
 * where the file first uses that class (0x805EEC90, 0x805EECB5-0x805EECC3, with the 0x80119178
 * object in .bss), and the three static pointers come last (0x805EECC4-0x805EECCF). Static data
 * members of a class template are emitted after the file's other data, which gives that order; a
 * function-local static pointer in the accessor does not. The creating function belongs to the
 * policy class and not to Singleton: as a member of Singleton, its name would be ambiguous in the
 * effect manager, which derives from Singleton and has virtual Create functions of its own.
 *
 * RTTI names only the instances for the effect manager, TCsdSystem and DefaultDebugListener. That
 * the other classes use these templates is inferred from the same code and from two facts about
 * their statics:
 * - A file that calls an accessor has its own copy of the object and of the 12-byte record that
 *   registers the destructor. The linker keeps only the first file's, except where a file's code
 *   addresses .bss through the section's start. In those files (DebugDisp.cpp, for one) the copies
 *   of the accessors that they call account for the end of .bss. A member function that is defined
 *   in its class and calls an accessor counts for every file that includes the class, also where
 *   nothing calls it. The records of such accessors stand in front of the file's own statics and
 *   the objects behind them.
 * - Every file in which the class is complete has a copy of the static pointer, also without a
 *   call, so the class derives from the template, as the effect manager does. The pointer of the
 *   land manager, for example, is in CameraManager.cpp's .sbss (0x805EDFBC), and its first call in
 *   TBlockManage.cpp.
 *
 * The calls of an accessor also show inline member functions that left no copy of their own. The
 * compiler of the PS2 release (SLUS-21261) expands Instance() where a caller uses a member of the
 * object, as in Instance()->m_count, but leaves it a call where Instance() is the object, or part
 * of an argument, of a call that is itself expanded. Where a function of that release calls
 * Instance() for a single access to a member, the access was therefore an inline member function.
 * The classes say which of their members were found in this way.
 *
 * The default policy is inferred: a default argument does not appear in the names. */
template <class T> class CreateStatic {
  public:
    static T *Create() {
        static T instance;

        return &instance;
    }
};

template <class T, class CreatePolicy = CreateStatic<T> > class Singleton {
  public:
    static T *Instance() {
        if (!s_instance) {
            s_instance = CreatePolicy::Create();
        }

        return s_instance;
    }

  private:
    static T *s_instance;
};

template <class T, class CreatePolicy> T *Singleton<T, CreatePolicy>::s_instance;

} // namespace System
} // namespace Sonicteam

#endif
