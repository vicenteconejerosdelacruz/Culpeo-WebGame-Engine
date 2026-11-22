import { useEffect, useState } from "react";
import { TopToolbar } from "./components/TopToolbar";
import { RightPanel } from "./components/RightPanel";
import { ViewportCanvas } from "./components/ViewportCanvas";
import { EngineBridge } from "./bridge/engineBridge";

export default function App() {
    // "stopped" | "playing" | "paused"
    const [playState, setPlayState] = useState("stopped");

    const [sceneObjects, setSceneObjects] = useState([]);
    const [selectedObject, setSelectedObject] = useState(null);

    useEffect(() => {
        window.CulpeoEditorUI = window.CulpeoEditorUI || {};
        console.log('defining window.CulpeoEditorUI')
        console.log(window.CulpeoEditorUI);
        const ui = window.CulpeoEditorUI;

        // C++ puede avisar si el estado de simulación cambió internamente
        ui.onPlayStateChanged = (nextState) => {
            if (nextState === "playing" || nextState === "paused" || nextState === "stopped") {
                setPlayState(nextState);
            }
        };

        // C++ puede enviar el JSON de jerarquía cuando cambie la escena
        ui.UpdateSceneHierarchy = (jsonString) => {
            try {
                const parsed = typeof jsonString === "string" ? JSON.parse(jsonString) : jsonString;
                const list = Array.isArray(parsed) ? parsed : (parsed?.objects ?? []);
                setSceneObjects(list);
            } catch (err) {
                console.error("Error parseando jerarquía desde C++:", err);
            }
        };

        return () => {
            delete ui.onPlayStateChanged;
            delete ui.onHierarchyUpdated;
        };
    }, []);

    const changeState = (nextState) => {
        setPlayState(nextState);
        EngineBridge.setPlayState(nextState);
    };

    const handlePlay = () => {
        if (playState !== "playing") {
            changeState("playing");
        }
    };

    const handlePause = () => {
        if (playState === "playing") {
            changeState("paused");
        } else if (playState === "paused") {
            changeState("playing");
        }
    };

    const handleStop = () => {
        if (playState !== "stopped") {
            changeState("stopped");
        }
    };

    const handleFileAction = (actionId) => {
        console.log("Acción de menú:", actionId);
    };

    return (
        <div className="editor-shell">
            <TopToolbar
                playState={playState}
                onPlay={handlePlay}
                onPause={handlePause}
                onStop={handleStop}
                onFileAction={handleFileAction}
            />

            <div className="editor-main">
                <ViewportCanvas />
                <RightPanel sceneObjects={sceneObjects} />
            </div>
        </div>
    );
}