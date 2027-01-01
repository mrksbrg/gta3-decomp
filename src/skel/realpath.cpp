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

char *realpath(const char *name, char *resolved)
{
   char *rpath, *dest = NULL;
   const char *start, *end, *rpath_limit;
   long int path_max;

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
      rpath = (char*)malloc(path_max);
      if (!rpath)
         return NULL;
   }
   else
      rpath = resolved;
   rpath_limit = rpath + path_max;

   if (name[0] != '/')
   {
      if (!getcwd(rpath, path_max))
      {
         rpath[0] = '\0';
         goto error;
      }
      dest = (char*)memchr(rpath, '\0', path_max);
   }
   else
   {
      rpath[0] = '/';
      dest = rpath + 1;
   }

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
         BackUpToPreviousFolder(rpath, dest);
      }
      else
      {
         size_t new_size;

         AddSeparatorIfMissing(dest);

         if (dest + (end - start) >= rpath_limit)
         {
            ptrdiff_t dest_offset = dest - rpath;
            char *new_rpath;

            if (resolved)
            {
               if (dest > rpath + 1)
                  dest--;
               *dest = '\0';
               goto error;
            }
            new_size = rpath_limit - rpath;
            if (end - start + 1 > path_max)
               new_size += end - start + 1;
            else
               new_size += path_max;
            new_rpath = (char *)realloc(rpath, new_size);
            if (!new_rpath)
               goto error;
            rpath = new_rpath;
            rpath_limit = rpath + new_size;

            dest = rpath + dest_offset;
         }

         dest = (char*)memcpy(dest, start, end - start);
         *dest = '\0';
      }
   }
   EndPath(rpath, dest);

   return rpath;

error:
   if (!resolved)
      free(rpath);
   return NULL;
}
#endif
