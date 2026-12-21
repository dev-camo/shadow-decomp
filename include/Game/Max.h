#ifndef GAME_MAX_H
#define GAME_MAX_H

/* The name and shared template are inferred from the signed comparison in Jump and the
 * unsigned comparison in ThreatObjHolder. Both return the first argument on ties. */
template <typename T> const T &Max(const T &a, const T &b) {
    return a < b ? b : a;
}

#endif
