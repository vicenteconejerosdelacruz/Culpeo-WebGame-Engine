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
            if (mod && typeof mod.onCanvasResize === "function") {
                mod.OnCanvasResize(width, height);
            }
        });
    },
};