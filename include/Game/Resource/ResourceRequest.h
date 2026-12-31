#ifndef GAME_RESOURCE_RESOURCEREQUEST_H
#define GAME_RESOURCE_RESOURCEREQUEST_H

/* Requests for single files of an archive. The hook of the first set-object type of a group
 * empties the list of requests, the hooks of the group's other types ask for the files that they
 * need, and the hook of the last type hands the list to the ResourceOneFileReq that loads them
 * (ResourceOneFileReq.h). The names in this header are inferred. */

/* Which files a request is for. It is an enumeration: the PS2 release (SLUS-21261) keeps it in one
 * byte (RequestResource is at 0x3167F0 there). */
enum ResourceRequestKind {
    REQUEST_FILE, /* a file that is loaded for itself */
    REQUEST_BIN   /* a .BIN file, loaded first; the files that it names are requested too */
};

/* Ask for a file by its name or by its index in the archive, unless the list has the same request
 * already. A name must be shorter than 32 characters. */
void RequestResource(const char *fileName, ResourceRequestKind kind);
void RequestResourceByIndex(int index, ResourceRequestKind kind);

#endif
