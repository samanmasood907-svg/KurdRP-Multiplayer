#import <Foundation/Foundation.h>
#import <dlfcn.h>

typedef void (*sh_game_start_t)(void);
typedef int (*sh_running_t)(void);

__attribute__((constructor))
static void InitScriptHookUnlocker(void) {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(5.0 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        [NSTimer scheduledTimerWithTimeInterval:2.0 repeats:YES block:^(NSTimer * _Nonnull timer) {
            void *handle = dlopen("@rpath/ScriptHookV.dylib", RTLD_NOLOAD);
            if (!handle) handle = dlopen(NULL, RTLD_NOW);
            if (handle) {
                sh_running_t isRunning = (sh_running_t)dlsym(handle, "sh_running");
                sh_game_start_t startHook = (sh_game_start_t)dlsym(handle, "sh_game_start");
                if (isRunning && startHook && isRunning() == 0) {
                    startHook();
                }
            }
        }];
    });
}
