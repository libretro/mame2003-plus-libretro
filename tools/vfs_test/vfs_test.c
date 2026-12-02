/* Content reaches the core through the frontend's VFS.
 *
 * Loads the built core with a VFS of its own that answers for paths
 * under a "vfstest://" prefix, which nothing but this VFS can resolve,
 * so the core gets anywhere with such a path only by going through the
 * VFS it was handed.  Every other path passes through to the local
 * file system (system and save directories).
 *
 *  - path check: the content path is checked through the VFS stat;
 *  - load (with a set name and a directory holding <set>.zip): the
 *    content path is checked, the archive is opened and read through
 *    the VFS, and the game runs.
 *
 * The core is opened with every symbol bound up front, so a library
 * that leaves one unresolved (a non-static inline the compiler did
 * not inline, as at -O0) fails to open.  Run against a DEBUG=1 build
 * for that, and against a SANITIZER=address,undefined build (with the
 * harness built the same way) for leaks over a load and unload.
 *
 * Usage:
 *   vfs_test <core library> <scratch dir> [<set name> <set dir>]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#else
#include <dlfcn.h>
#endif

#include <libretro.h>

#define PREFIX     "vfstest://"
#define PREFIX_LEN (sizeof(PREFIX) - 1)

struct retro_vfs_file_handle
{
   FILE *fp;
   char *path;
};

static char vfs_root[1024];
static char scratch_dir[1024];
static unsigned vfs_stats;
static unsigned vfs_opens;
static unsigned long vfs_bytes;
static unsigned failures;

#define CHECK(cond, msg) \
   do { \
      if (!(cond)) \
      { \
         fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, msg); \
         failures++; \
      } \
   } while (0)

/* A path under the prefix resolved against the VFS root; any other
 * path as it is.  Returns whether the path was under the prefix. */
static int vfs_resolve(const char *path, char *out, size_t len)
{
   if (strncmp(path, PREFIX, PREFIX_LEN))
   {
      snprintf(out, len, "%s", path);
      return 0;
   }
   path += PREFIX_LEN;
   while (*path == '/' || *path == '\\')
      path++;
   snprintf(out, len, "%s/%s", vfs_root, path);
   return 1;
}

static const char *RETRO_CALLCONV vfs_get_path(struct retro_vfs_file_handle *h)
{
   return h->path;
}

static struct retro_vfs_file_handle *RETRO_CALLCONV vfs_open(
      const char *path, unsigned mode, unsigned hints)
{
   char real[2048];
   const char *m = "rb";
   struct retro_vfs_file_handle *h;
   FILE *fp;
   int ours = vfs_resolve(path, real, sizeof(real));

   (void)hints;
   if (mode == RETRO_VFS_FILE_ACCESS_WRITE)
      m = "wb";
   else if (mode == RETRO_VFS_FILE_ACCESS_READ_WRITE)
      m = "w+b";
   else if (mode == (RETRO_VFS_FILE_ACCESS_READ_WRITE
            | RETRO_VFS_FILE_ACCESS_UPDATE_EXISTING))
      m = "r+b";
   if (!(fp = fopen(real, m)))
      return NULL;
   if (ours)
      vfs_opens++;
   h       = (struct retro_vfs_file_handle*)malloc(sizeof(*h));
   h->fp   = fp;
   h->path = (char*)malloc(strlen(path) + 1);
   strcpy(h->path, path);
   return h;
}

static int RETRO_CALLCONV vfs_close(struct retro_vfs_file_handle *h)
{
   fclose(h->fp);
   free(h->path);
   free(h);
   return 0;
}

static int64_t RETRO_CALLCONV vfs_size(struct retro_vfs_file_handle *h)
{
   long pos = ftell(h->fp);
   long end;
   fseek(h->fp, 0, SEEK_END);
   end = ftell(h->fp);
   fseek(h->fp, pos, SEEK_SET);
   return end;
}

static int64_t RETRO_CALLCONV vfs_tell(struct retro_vfs_file_handle *h)
{
   return ftell(h->fp);
}

static int64_t RETRO_CALLCONV vfs_seek(struct retro_vfs_file_handle *h,
      int64_t offset, int position)
{
   int whence = SEEK_SET;
   if (position == RETRO_VFS_SEEK_POSITION_CURRENT)
      whence = SEEK_CUR;
   else if (position == RETRO_VFS_SEEK_POSITION_END)
      whence = SEEK_END;
   if (fseek(h->fp, (long)offset, whence))
      return -1;
   return ftell(h->fp);
}

static int64_t RETRO_CALLCONV vfs_read(struct retro_vfs_file_handle *h,
      void *s, uint64_t len)
{
   size_t got = fread(s, 1, (size_t)len, h->fp);
   if (!strncmp(h->path, PREFIX, PREFIX_LEN))
      vfs_bytes += (unsigned long)got;
   return (int64_t)got;
}

static int64_t RETRO_CALLCONV vfs_write(struct retro_vfs_file_handle *h,
      const void *s, uint64_t len)
{
   return (int64_t)fwrite(s, 1, (size_t)len, h->fp);
}

static int RETRO_CALLCONV vfs_flush(struct retro_vfs_file_handle *h)
{
   return fflush(h->fp);
}

static int RETRO_CALLCONV vfs_remove(const char *path)
{
   char real[2048];
   vfs_resolve(path, real, sizeof(real));
   return remove(real);
}

static int RETRO_CALLCONV vfs_rename(const char *old_path, const char *new_path)
{
   char a[2048], b[2048];
   vfs_resolve(old_path, a, sizeof(a));
   vfs_resolve(new_path, b, sizeof(b));
   return rename(a, b);
}

static int64_t RETRO_CALLCONV vfs_truncate(struct retro_vfs_file_handle *h,
      int64_t length)
{
   (void)h; (void)length;
   return -1;
}

static int RETRO_CALLCONV vfs_stat(const char *path, int32_t *size)
{
   char real[2048];
   struct stat st;
   int ours = vfs_resolve(path, real, sizeof(real));
   if (ours)
      vfs_stats++;
   if (stat(real, &st))
      return 0;
   if (size)
      *size = (int32_t)st.st_size;
   return RETRO_VFS_STAT_IS_VALID
      | ((st.st_mode & S_IFMT) == S_IFDIR ? RETRO_VFS_STAT_IS_DIRECTORY : 0);
}

static int RETRO_CALLCONV vfs_mkdir(const char *dir)
{
   char real[2048];
   vfs_resolve(dir, real, sizeof(real));
#ifdef _WIN32
   return _mkdir(real) ? -1 : 0;
#else
   return mkdir(real, 0755) ? -1 : 0;
#endif
}

static struct retro_vfs_dir_handle *RETRO_CALLCONV vfs_opendir(
      const char *dir, bool include_hidden)
{
   (void)dir; (void)include_hidden;
   return NULL;
}

static bool RETRO_CALLCONV vfs_readdir(struct retro_vfs_dir_handle *d)
{
   (void)d;
   return false;
}

static const char *RETRO_CALLCONV vfs_dirent_get_name(struct retro_vfs_dir_handle *d)
{
   (void)d;
   return NULL;
}

static bool RETRO_CALLCONV vfs_dirent_is_dir(struct retro_vfs_dir_handle *d)
{
   (void)d;
   return false;
}

static int RETRO_CALLCONV vfs_closedir(struct retro_vfs_dir_handle *d)
{
   (void)d;
   return 0;
}

static struct retro_vfs_interface vfs_iface;

/* ------------------------------------------------------------------ */
/* Frontend callbacks                                                  */
/* ------------------------------------------------------------------ */

static void RETRO_CALLCONV log_printf(enum retro_log_level level, const char *fmt, ...)
{
   va_list ap;
   if (level < RETRO_LOG_WARN && !getenv("VFS_TEST_VERBOSE"))
      return;
   va_start(ap, fmt);
   vfprintf(stderr, fmt, ap);
   va_end(ap);
}

static bool RETRO_CALLCONV environment(unsigned cmd, void *data)
{
   switch (cmd)
   {
      case RETRO_ENVIRONMENT_GET_VFS_INTERFACE:
      {
         struct retro_vfs_interface_info *info =
            (struct retro_vfs_interface_info*)data;
         if (info->required_interface_version > 3)
            return false;
         info->required_interface_version = 3;
         info->iface                      = &vfs_iface;
         return true;
      }
      case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
         ((struct retro_log_callback*)data)->log = log_printf;
         return true;
      case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
      case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
         *(const char**)data = scratch_dir;
         return true;
      case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
         return true;
      default:
         break;
   }
   return false;
}

static void RETRO_CALLCONV video_refresh(const void *d, unsigned w, unsigned h, size_t p)
{ (void)d; (void)w; (void)h; (void)p; }
static void RETRO_CALLCONV audio_sample(int16_t l, int16_t r) { (void)l; (void)r; }
static size_t RETRO_CALLCONV audio_batch(const int16_t *d, size_t f) { (void)d; return f; }
static void RETRO_CALLCONV input_poll(void) { }
static int16_t RETRO_CALLCONV input_state(unsigned p, unsigned d, unsigned i, unsigned id)
{ (void)p; (void)d; (void)i; (void)id; return 0; }

/* ------------------------------------------------------------------ */
/* Core entry points                                                   */
/* ------------------------------------------------------------------ */

struct core
{
   void (RETRO_CALLCONV *set_environment)(retro_environment_t);
   void (RETRO_CALLCONV *set_video_refresh)(retro_video_refresh_t);
   void (RETRO_CALLCONV *set_audio_sample)(retro_audio_sample_t);
   void (RETRO_CALLCONV *set_audio_sample_batch)(retro_audio_sample_batch_t);
   void (RETRO_CALLCONV *set_input_poll)(retro_input_poll_t);
   void (RETRO_CALLCONV *set_input_state)(retro_input_state_t);
   void (RETRO_CALLCONV *init)(void);
   void (RETRO_CALLCONV *deinit)(void);
   bool (RETRO_CALLCONV *load_game)(const struct retro_game_info*);
   void (RETRO_CALLCONV *unload_game)(void);
   void (RETRO_CALLCONV *run)(void);
};

static void *core_sym(void *lib, const char *name)
{
#ifdef _WIN32
   return (void*)GetProcAddress((HMODULE)lib, name);
#else
   return dlsym(lib, name);
#endif
}

static int core_open(const char *path, struct core *c)
{
   void *lib;
#ifdef _WIN32
   lib = (void*)LoadLibraryA(path);
   if (!lib)
   {
      fprintf(stderr, "LoadLibrary: error %lu\n", (unsigned long)GetLastError());
      return 0;
   }
#else
   /* RTLD_NOW: a symbol the library leaves unresolved fails here */
   lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
   if (!lib)
   {
      fprintf(stderr, "dlopen: %s\n", dlerror());
      return 0;
   }
#endif
#define SYM(field, name) *(void**)(&c->field) = core_sym(lib, name)
   SYM(set_environment,        "retro_set_environment");
   SYM(set_video_refresh,      "retro_set_video_refresh");
   SYM(set_audio_sample,       "retro_set_audio_sample");
   SYM(set_audio_sample_batch, "retro_set_audio_sample_batch");
   SYM(set_input_poll,         "retro_set_input_poll");
   SYM(set_input_state,        "retro_set_input_state");
   SYM(init,                   "retro_init");
   SYM(deinit,                 "retro_deinit");
   SYM(load_game,              "retro_load_game");
   SYM(unload_game,            "retro_unload_game");
   SYM(run,                    "retro_run");
#undef SYM
   return c->set_environment && c->init && c->load_game && c->run;
}

int main(int argc, char **argv)
{
   struct core c;
   struct retro_game_info game;
   char content[1200];
   bool loaded;

   if (argc != 3 && argc != 5)
   {
      fprintf(stderr,
            "usage: %s <core library> <scratch dir> [<set name> <set dir>]\n",
            argv[0]);
      return 2;
   }
   snprintf(scratch_dir, sizeof(scratch_dir), "%s", argv[2]);
   snprintf(vfs_root, sizeof(vfs_root), "%s", argc == 5 ? argv[4] : argv[2]);

   memset(&vfs_iface, 0, sizeof(vfs_iface));
   vfs_iface.get_path        = vfs_get_path;
   vfs_iface.open            = vfs_open;
   vfs_iface.close           = vfs_close;
   vfs_iface.size            = vfs_size;
   vfs_iface.tell            = vfs_tell;
   vfs_iface.seek            = vfs_seek;
   vfs_iface.read            = vfs_read;
   vfs_iface.write           = vfs_write;
   vfs_iface.flush           = vfs_flush;
   vfs_iface.remove          = vfs_remove;
   vfs_iface.rename          = vfs_rename;
   vfs_iface.truncate        = vfs_truncate;
   vfs_iface.stat            = vfs_stat;
   vfs_iface.mkdir           = vfs_mkdir;
   vfs_iface.opendir         = vfs_opendir;
   vfs_iface.readdir         = vfs_readdir;
   vfs_iface.dirent_get_name = vfs_dirent_get_name;
   vfs_iface.dirent_is_dir   = vfs_dirent_is_dir;
   vfs_iface.closedir        = vfs_closedir;

   memset(&c, 0, sizeof(c));
   if (!core_open(argv[1], &c))
   {
      fprintf(stderr, "FAIL: could not open %s as a core\n", argv[1]);
      return 1;
   }
   c.set_environment(environment);
   c.set_video_refresh(video_refresh);
   c.set_audio_sample(audio_sample);
   c.set_audio_sample_batch(audio_batch);
   c.set_input_poll(input_poll);
   c.set_input_state(input_state);
   c.init();

   memset(&game, 0, sizeof(game));
   game.path = content;

   if (argc == 3)
   {
      /* path check: a path only the VFS knows, naming nothing */
      snprintf(content, sizeof(content), PREFIX "vfs_test_absent.zip");
      loaded = c.load_game(&game);
      CHECK(!loaded, "content that does not exist was loaded");
      CHECK(vfs_stats > 0, "the content path was not checked through the VFS");
      if (!failures)
         fprintf(stderr, "[pass] path check (%u VFS stats)\n", vfs_stats);
   }
   else
   {
      unsigned i;
      snprintf(content, sizeof(content), PREFIX "%s.zip", argv[3]);
      loaded = c.load_game(&game);
      CHECK(loaded, "content under the VFS prefix did not load");
      CHECK(vfs_stats > 0, "the content path was not checked through the VFS");
      CHECK(vfs_opens > 0, "the archive was not opened through the VFS");
      CHECK(vfs_bytes > 0, "the archive was not read through the VFS");
      if (loaded)
      {
         for (i = 0; i < 30; i++)
            c.run();
         c.unload_game();
      }
      if (!failures)
         fprintf(stderr, "[pass] load (%u stats, %u opens, %lu bytes through the VFS)\n",
               vfs_stats, vfs_opens, vfs_bytes);
   }

   c.deinit();
   if (failures)
   {
      fprintf(stderr, "%u failure(s)\n", failures);
      return 1;
   }
   return 0;
}
