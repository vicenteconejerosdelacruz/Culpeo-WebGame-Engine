import { useEffect, useMemo, useState } from "react";
import { buildHierarchyTree } from "../utils/hierarchyTree";
import { SceneTree } from "./SceneTree";
import { drawAttributes } from "./drawAttributes";
import { EngineBridge } from "../bridge/engineBridge";

const HeaderItem = ({
        title,
        onClick,
        used,
        closable=false,
        onClose=null,
    }) => {
    return (
        <span className={used?"subpanel-count current":"subpanel-count"} onClick={onClick}>{title}
            {closable?<button type="button" className="object-tab-close" aria-label={`Cerrar ${title}`}
                onClick={(e) => {
                    e.stopPropagation()
                    onClose()
                }}
            >×</button>:null
            }
        </span>
    )
}

const ObjectDetail = ({activeObject, handleAttributeChange, hierarchyTree, templates, onDeleteController}) =>
{
    return (
        <div className="object-details-panel">
            <ul className="object-attributes-list">
                {drawAttributes(
                    activeObject,
                    handleAttributeChange,
                    [],
                    { sceneHierarchy: hierarchyTree, templates },
                    onDeleteController
                )}
            </ul>
        </div>
    )
}

function getObjectKey(obj) {
    if (!obj || typeof obj !== "object") return null;
    return obj.uuid ?? obj.id ?? obj.fullPath ?? obj.name ?? null;
}

export function RightPanel({
    sceneObjects = [],
    selectedSceneObject = null,
    setSelectedSceneObject, 
    openedSceneObjects = [],
    closeSceneObject,
    templates = [],
}) {
    // const [openObjectUuids, setOpenObjectUuids] = useState([]);
    // const [selectedTemplateId, setSelectedTemplateId] = useState(null);
    // const [activeObjectUuid, setActiveObjectUuid] = useState(null);

    const hierarchyTree = useMemo(
        () => buildHierarchyTree(sceneObjects),
        [sceneObjects]
    );

    const objectsByUuid = useMemo(() => {
        const map = new Map();
        //for (const obj of sceneObjects) {
        for (const obj of openedSceneObjects)
        {
            const key = getObjectKey(obj);
            if (key != null) {
                map.set(String(key), obj);
            }
        }
        return map;
    }, [openedSceneObjects]);

    /*
    useEffect(() => {
        setOpenObjectUuids((prev) => {
            const filtered = prev.filter((uuid) => objectsByUuid.has(uuid));
            return filtered.length === prev.length ? prev : filtered;
        });
    }, [objectsByUuid]);

    useEffect(() => {
        if (openObjectUuids.length === 0) {
            setActiveObjectUuid(null);
            return;
        }
        if (!activeObjectUuid || !openObjectUuids.includes(activeObjectUuid)) {
            setActiveObjectUuid(openObjectUuids[openObjectUuids.length - 1]);
        }
    }, [openObjectUuids, activeObjectUuid]);
    */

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

    const handleCloseTab = (uuid) => {
        /*
        e.stopPropagation();

        setOpenObjectUuids((prev) => {
            const idx = prev.indexOf(uuidToClose);
            if (idx === -1) return prev;

            const next = prev.filter((u) => u !== uuidToClose);

            if (activeObjectUuid === uuidToClose) {
                const fallback = next[idx] ?? next[idx - 1] ?? null;
                setActiveObjectUuid(fallback);
            }

            return next;
        });
        */
    };

    // const hasOpenInspectorTabs = openObjectUuids.length > 0;
    // const activeObject = activeObjectUuid
    //     ? objectsByUuid.get(activeObjectUuid) ?? null
    //     : null;

    const handleTemplateClick = (tpl) => {
        //setSelectedTemplateId(tpl.id ?? tpl.name);
    };

    const handleAttributeChange = (obj, att, value) => {
        const uuid = String(getObjectKey(obj));
        EngineBridge.notifyObjectAttributeUpdate(uuid,att.name,value);
    };

    const handleDeleteController = (uuid) => {
        EngineBridge.notifyDeleteController(uuid)
    }

    return (
        <aside className="right-panel">
            {/* Subpanel superior: Árbol de jerarquías OR Inspector con tabs de objetos abiertos */}
            <section className="subpanel subpanel-scene" aria-label="Scene Objects and Inspector">
                <header className="subpanel-header">
                    <HeaderItem title={"Scene Objects"} onClick={()=>{setSelectedSceneObject(null)}} used={selectedSceneObject===null}/>
                    {openedSceneObjects.map((o,k)=>
                        <HeaderItem key={k} title={o.name} onClick={()=>{setSelectedSceneObject(o.uuid)}} used={o.uuid === selectedSceneObject} closable={true} onClose={()=>{closeSceneObject(o.uuid)}}/>
                    )}
                </header>

                <div className="subpanel-body">
                    {selectedSceneObject===null?
                    <SceneTree
                        tree={hierarchyTree}
                        selectedId={null}
                        onSelect={handleSelectSceneObject}
                    />:
                    <ObjectDetail
                        activeObject={objectsByUuid.get(selectedSceneObject)}
                        handleAttributeChange={handleAttributeChange}
                        hierarchyTree={hierarchyTree}
                        templates={templates}
                        onDeleteController={handleDeleteController}
                    />
                    }
                    {/*
                    {hasOpenInspectorTabs ? (
                        <div className="inspector-view">
                            <div className="object-tabs-bar" role="tablist" aria-label="Open Scene Objects">
                                {openObjectUuids.map((uuid) => {
                                    const obj = objectsByUuid.get(uuid);
                                    const label = obj?.name ?? uuid;
                                    const isActive = uuid === activeObjectUuid;

                                    return (
                                        <div
                                            key={uuid}
                                            role="tab"
                                            aria-selected={isActive}
                                            className={`object-tab ${isActive ? "active" : ""}`}
                                            onClick={() => setActiveObjectUuid(uuid)}
                                            title={obj?.fullPath ?? label}
                                        >
                                            <span className="object-tab-label">{label}</span>
                                            <button
                                                type="button"
                                                className="object-tab-close"
                                                aria-label={`Cerrar ${label}`}
                                                onClick={(e) => handleCloseTab(e, uuid)}
                                            >
                                                ×
                                            </button>
                                        </div>
                                    );
                                })}
                            </div>

                            {activeObject && (
                                <div className="object-details-panel">

                                    <ul className="object-attributes-list">
                                        {drawAttributes(
                                            activeObject,
                                            handleAttributeChange,
                                            [],
                                            { sceneHierarchy: hierarchyTree, templates }
                                        )}
                                    </ul>
                                </div>
                            )}
                        </div>
                    ) : (
                        <SceneTree
                            tree={hierarchyTree}
                            selectedId={null}
                            onSelect={handleSelectSceneObject}
                        />
                    )}
                */}
                </div>
            </section>

            {/* Subpanel inferior: Templates del proyecto */}
            {/*
            <section className="subpanel subpanel-templates" aria-label="Project Templates">
                <header className="subpanel-header">
                    <span className="subpanel-title">Project Templates</span>
                    <span className="subpanel-count">{templates.length}</span>
                </header>
                <div className="subpanel-body">
                    {templates.length === 0 ? (
                        <div className="panel-empty">Sin templates cargados</div>
                    ) : (
                        <ul className="template-list">
                            {templates.map((tpl, idx) => {
                                const id = tpl.id ?? tpl.name ?? idx;
                                const name = typeof tpl === "string" ? tpl : (tpl.name ?? `Template_${idx}`);
                                const isSelected = id === selectedTemplateId;

                                return (
                                    <li key={id}>
                                        <button
                                            type="button"
                                            className={`template-item ${isSelected ? "selected" : ""}`}
                                            onClick={() => handleTemplateClick(typeof tpl === "string" ? { id, name } : tpl)}
                                        >
                                            <span className="tree-icon" aria-hidden="true">📄</span>
                                            <span className="tree-label">{name}</span>
                                        </button>
                                    </li>
                                );
                            })}
                        </ul>
                    )}
                </div>
            </section>
            */}
        </aside>
    );
}