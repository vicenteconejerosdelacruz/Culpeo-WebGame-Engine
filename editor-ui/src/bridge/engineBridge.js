let isReady = false;
const queue = [];

function run(fn) {
    if (isReady) {
        fn();
    } else {
        queue.push(fn);
    }
}

export const EngineBridge = {
    init() {
        console.log('calling EngineBridge.init()')
        const mod = (window.Module = window.Module || {});

        const prevInit = mod.onRuntimeInitialized;
        mod.onRuntimeInitialized = () => {
            isReady = true;
            while (queue.length > 0) {
                queue.shift()();
            }
            if (typeof prevInit === "function") {
                prevInit();
            }
        };
    },

    setPlayState(state) {
        run(() => {
            const mod = window.Module;
            if (!mod) return;

            if (state === "playing" && typeof mod.onEditorPlay === "function") {
                mod.OnEditorPlay();
            } else if (state === "paused" && typeof mod.onEditorPause === "function") {
                mod.OnEditorPause();
            } else if (state === "stopped" && typeof mod.onEditorStop === "function") {
                mod.OnEditorStop();
            }
        });
    },

    notifyCanvasResized(width, height) {
        run(() => {
            const mod = window.Module;
            const fn = mod?.OnCanvasResize;
            if (typeof fn === "function") {
                fn.call(mod, width, height);
            } else {
                console.log("bad mod");
            }
        });
    },
    notifyObjectAttributeUpdate(uuid, attName, attValue) {
        run(() => {
            const mod = window.Module;
            const fn = mod?.OnObjectAttributeUpdate;
            if (typeof fn === "function") {
                fn.call(mod, uuid, attName, JSON.stringify(attValue));
            } else {
                console.log("bad mod");
            }
        });
    },
    notifyAddController(uuid, controller) {
        run(() => {
            const mod = window.Module;
            const fn = mod?.OnAddController;
            if (typeof fn === "function") {
                fn.call(mod, uuid, controller);
            } else {
                console.log("bad mod");
            }
        })
    },
    notifyDeleteController(uuid) {
        run(() => {
            const mod = window.Module;
            const fn = mod?.OnDeleteController;
            if (typeof fn === "function") {
                fn.call(mod, uuid);
            } else {
                console.log("bad mod");
            }
        })
    },
    CreateSceneObject(fullpath) {
        run(() => {
            const mod = window.Module;
            const fn = mod?.OnCreateSceneObject;
            if (typeof fn === "function") {
                fn.call(mod, fullpath);
            } else {
                console.log("bad mod");
            }
        })
    },
    OpenSceneObject(uuid)
    {
        run(()=>
        {
            const mod = window.Module;
            const fn = mod?.OpenSceneObject;
            if (typeof fn === "function") {
                fn.call(mod, uuid);
            }
        })
    },
    SetPlayState(state)
    {
        run(()=>
        {
            const mod = window.Module;
            const fn = mod?.SetPlayState;
            if (typeof fn === "function") {
                fn.call(mod, state);
            }
        })
    }
};