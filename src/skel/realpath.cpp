#include "common.h"
#include "crossplatform.h"

#ifdef __SWITCH__
static bool
IsParentFolder(const char *start, const char *end)
{
   return end - start == 2 && start[0] == '.' && start[1] == '.';
}

static void
BackUpToPreviousFolder(const char *rpath, char *&dest)
{
   if (dest > rpath + 1)
      while ((--dest)[-1] != '/')
         ;
}

static void
FindNextComponent(const char *&start, const char *&end)
{
   /* Skip sequence of multiple path-separators.  */
   while (*start == '/')
      ++start;

   /* Find end of path component.  */
   for (end = start; *end && *end != '/'; ++end)
      /* Nothing.  */;
}

static void
EndPath(const char *rpath, char *dest)
{
   if (dest > rpath + 1 && dest[-1] == '/')
      --dest;
   *dest = '\0';
}

static void
AddSeparatorIfMissing(char *&dest)
{
   if (dest[-1] != '/')
      *dest++ = '/';
}

static long int
FindPathMax(const char *name)
{
   long int path_max;

#ifdef PATH_MAX
   path_max = PATH_MAX;
#else
   path_max = pathconf(name, _PC_PATH_MAX);
   if (path_max <= 0)
      path_max = 1024;
#endif
   return path_max;
}

/* The path that is being resolved, and the memory it stands in.  */
struct tResolvedPath
{
   char *start;
   char *dest;
   const char *limit;
};

static void
CopyComponent(const char *start, const char *end, tResolvedPath &path)
{
   path.dest = (char*)memcpy(path.dest, start, end - start);
   *path.dest = '\0';
}

static bool
MakeRoom(const char *resolved, ptrdiff_t length, long int path_max, tResolvedPath &path)
{
   size_t new_size;
   ptrdiff_t dest_offset = path.dest - path.start;
   char *new_rpath;

   if (resolved)
   {
      if (path.dest > path.start + 1)
         path.dest--;
      *path.dest = '\0';
      return true;
   }
   new_size = path.limit - path.start;
   if (length + 1 > path_max)
      new_size += length + 1;
   else
      new_size += path_max;
   new_rpath = (char *)realloc(path.start, new_size);
   if (!new_rpath)
      return true;
   path.start = new_rpath;
   path.limit = path.start + new_size;

   path.dest = path.start + dest_offset;
   return false;
}

static bool
ResolveComponents(const char *name, const char *resolved, long int path_max, tResolvedPath &path)
{
   const char *start, *end;

   for (start = end = name; *start; start = end)
   {
      FindNextComponent(start, end);

      if (end - start == 0)
         break;
      else if (end - start == 1 && start[0] == '.')
         /* nothing */;
      else if (IsParentFolder(start, end))
      {
         /* Back up to previous component, ignore if at root already.  */
         BackUpToPreviousFolder(path.start, path.dest);
      }
      else
      {
         AddSeparatorIfMissing(path.dest);

         if (path.dest + (end - start) >= path.limit && MakeRoom(resolved, end - start, path_max, path))
            return true;

         CopyComponent(start, end, path);
      }
   }
   return false;
}

static bool
StartPath(const char *name, long int path_max, tResolvedPath &path)
{
   if (name[0] != '/')
   {
      if (!getcwd(path.start, path_max))
      {
         path.start[0] = '\0';
         return true;
      }
      path.dest = (char*)memchr(path.start, '\0', path_max);
   }
   else
   {
      path.start[0] = '/';
      path.dest = path.start + 1;
   }
   return false;
}

static bool
FillPath(const char *name, const char *resolved, long int path_max, tResolvedPath &path)
{
   if (StartPath(name, path_max, path))
      return true;

   if (ResolveComponents(name, resolved, path_max, path))
      return true;
   return false;
}

char *realpath(const char *name, char *resolved)
{
   long int path_max;
   tResolvedPath path;
   path.dest = NULL;

   /* As per Single Unix Specification V2 we must return an error if
      either parameter is a null pointer.  We extend this to allow
      the RESOLVED parameter to be NULL in case the we are expected to
      allocate the room for the return value.  */
   if (!name)
      return NULL;

   /* As per Single Unix Specification V2 we must return an error if
      the name argument points to an empty string.  */
   if (name[0] == '\0')
      return NULL;

   path_max = FindPathMax(name);

   if (!resolved)
   {
      path.start = (char*)malloc(path_max);
      if (!path.start)
         return NULL;
   }
   else
      path.start = resolved;
   path.limit = path.start + path_max;

   if (FillPath(name, resolved, path_max, path))
      goto error;
   EndPath(path.start, path.dest);

   return path.start;

error:
   if (!resolved)
      free(path.start);
   return NULL;
}
#endif
