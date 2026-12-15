import { useEffect, useState, useMemo } from "react";
import { TopToolbar } from "./components/TopToolbar";
import { RightPanel } from "./components/RightPanel";
import { ViewportCanvas } from "./components/ViewportCanvas";
import { EngineBridge } from "./bridge/engineBridge";
import { getObjectKey,  patchJObject, byType } from "./utils/JObject"

export default function App() {
    // "stopped" | "playing" | "paused"
    const [playState, setPlayState] = useState("stopped");

    //scene objects
    const [sceneObjects, setSceneObjects] = useState([]);
    const [selectedSceneObject, setSelectedSceneObject] = useState(null);
    const [openedSceneObjects, setOpenedSceneObjects] = useState([])

    const [gameControllers, setGameControllers] = useState([])
    const [controllers, setControllers] = useState([])
    const controllersByType = byType(controllers)
    
    //templates
    const [templates, setTemplates] = useState([]);
    const templatesByType = byType(templates)

    useEffect(() => {
        window.CulpeoEditorUI = window.CulpeoEditorUI || {};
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
                // console.log(list)
                setSceneObjects(list);
            } catch (err) {
                console.error("Error parseando jerarquía de escena desde C++:", err);
            }
        };
        
        ui.UpdateSceneHierarchySceneObjectName = (uuid, name) => 
        {
            setSceneObjects(values=>
                values.map(o=>{
                    if(o.uuid !== uuid)
                        return o;
                    return {uuid, name}
                })
            );
            setOpenedSceneObjects(values=>
                values.map(o=>{
                    if(o.uuid !== uuid)
                        return o;
                    return {...o, name}
                })
            )
        }

        //this will patch opened scene objects
        ui.PatchSceneObject = (uuid, jsonString) => {
            try
            {
                let elemIdx = openedSceneObjects.findIndex(o=>o.uuid===uuid)
                if(elemIdx===-1) return

                let newObjects = JSON.parse(JSON.stringify(openedSceneObjects))
                const patch = typeof jsonString === "string" ? JSON.parse(jsonString) : jsonString
                patchJObject(newObjects[elemIdx], patch)

                setOpenedSceneObjects(newObjects)
            } catch(err) {
                console.error("Error parsing scene object patch from C++:", err);
            }
        }

        // C++ puede enviar el JSON de jerarquía cuando cambie la escena
        ui.UpdateTemplates = (jsonString) => {
            try {
                const parsed = typeof jsonString === "string" ? JSON.parse(jsonString) : jsonString;
                const list = Array.isArray(parsed) ? parsed : (parsed?.objects ?? []);
                // console.log(list)
                setTemplates(list);
            } catch (err) {
                console.error("Error parseando jerarquía de templates desde C++:", err);
            }
        };

        ui.OpenSceneObject = (jsonString) => {
            try {
                const parsed = typeof jsonString === "string" ? JSON.parse(jsonString) : jsonString;
                let index = openedSceneObjects.findIndex(sceneObject => {
                    return sceneObject.uuid === parsed.uuid
                })
                if(index === -1)
                {
                    setOpenedSceneObjects(values=>[...values, parsed ])
                }
                else
                {
                    let newValues = [...openedSceneObjects]
                    newValues.splice(index, 1, parsed)
                    setOpenedSceneObjects(newValues)
                }
                setSelectedSceneObject(parsed.uuid)

            } catch (err) {
                console.error("Error parseando scene object desde C++:", err);
            }
        }

        ui.UpdateControllers = (jsonString) => {
            try {
                const parsed = typeof jsonString === "string" ? JSON.parse(jsonString) : jsonString;
                setGameControllers(parsed)
            } catch (err) {
                console.error("Error parseando scene object desde C++:", err);
            }            
        }

        ui.UpdateSceneControllers = (jsonString) => {
            try {
                const parsed = typeof jsonString === "string" ? JSON.parse(jsonString) : jsonString;
                setControllers(parsed)
            } catch (err) {
                console.error("Error parseando scene object desde C++:", err);
            }
        }

        ui.UpdatePlayState = (playState) =>
        {
            setPlayState(playState)
        }

        return () => {
            delete ui.onPlayStateChanged;
            delete ui.onHierarchyUpdated;
        };
    }, [
        openedSceneObjects,
        setSelectedSceneObject,
        setOpenedSceneObjects,
        setGameControllers,
        setControllers,
    ]);

    const changeState = (nextState) => {
        // setPlayState(nextState);
        // EngineBridge.setPlayState(nextState);
    };

    const handlePlay = () => {
        if (playState !== "playing") {
            EngineBridge.SetPlayState("playing")
        }
    };

    const handlePause = () => {
        if (playState === "playing") {
            EngineBridge.SetPlayState("paused")
        } else if (playState === "paused") {
            EngineBridge.SetPlayState("playing")
        }
    };

    const handleStop = () => {
        if (playState !== "stopped") {
            EngineBridge.SetPlayState("stopped")
        }
    };

    const handleFileAction = (actionId) => {
        console.log("Acción de menú:", actionId);
    };

    const handleSelectSceneObject = (obj) => {
        const key = getObjectKey(obj);
        if (key == null) return;
        const uuid = String(key);

        if(openedSceneObjects.some(o=>o.uuid===uuid)) {
            setSelectedSceneObject(uuid)
            return
        }
        
        EngineBridge.OpenSceneObject(uuid);
    };

    const closeSceneObject = (uuid) => {
        if(selectedSceneObject === uuid)
        {
            setSelectedSceneObject(null)
        }
        let newSceneObjects = openedSceneObjects.filter(o=>o.uuid !== uuid)
        setOpenedSceneObjects(newSceneObjects)
    }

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
                <RightPanel
                    sceneObjects={sceneObjects}
                    selectedSceneObject={selectedSceneObject}
                    handleSelectSceneObject={handleSelectSceneObject}
                    setSelectedSceneObject={setSelectedSceneObject}
                    openedSceneObjects={openedSceneObjects}
                    closeSceneObject={closeSceneObject}
                    gameControllers={gameControllers}
                    controllersByType={controllersByType}
                    templates={templates}
                    templatesByType={templatesByType}
                />
            </div>
        </div>
    );
}