import { useEffect, useMemo, useState } from "react";
import { buildHierarchyTree } from "../utils/hierarchyTree";
import { SceneTree } from "./SceneTree";
import { drawAttributes } from "./drawAttributes";
import { EngineBridge } from "../bridge/engineBridge";
import { getObjectKey } from "../utils/JObject"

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

const ObjectDetail = ({activeObject, handleAttributeChange, hierarchyTree, templates, onAddController, onDeleteController, gameControllers, controllersByType, templatesByType}) =>
{
    return (
        <div className="object-details-panel">
            <ul className="object-attributes-list">
                {drawAttributes(
                    activeObject,
                    handleAttributeChange,
                    [],
                    { sceneHierarchy: hierarchyTree, templates },
                    onAddController,
                    onDeleteController,
                    gameControllers,
                    controllersByType,
                    templatesByType
                )}
            </ul>
        </div>
    )
}

export function RightPanel({
    sceneObjects = [],
    selectedSceneObject = null,
    setSelectedSceneObject,
    handleSelectSceneObject, 
    openedSceneObjects = [],
    closeSceneObject,
    templates = [],
    gameControllers = [],
    controllersByType,
    templatesByType,
}) {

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

    const handleTemplateClick = (tpl) => {
        //setSelectedTemplateId(tpl.id ?? tpl.name);
    };

    const CreateSceneObject = (fullpath) => {
        EngineBridge.CreateSceneObject(fullpath)
    }

    const handleAttributeChange = (obj, att, value) => {
        EngineBridge.notifyObjectAttributeUpdate(obj.uuid, att, value);
    };

    const handleAddController = (uuid, controller) => {
        EngineBridge.notifyAddController(uuid, controller)
    }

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
                        onCreateObject={CreateSceneObject}
                    />:
                    <ObjectDetail
                        activeObject={objectsByUuid.get(selectedSceneObject)}
                        handleAttributeChange={handleAttributeChange}
                        hierarchyTree={hierarchyTree}
                        templates={templates}
                        onAddController={handleAddController}
                        onDeleteController={handleDeleteController}
                        gameControllers={gameControllers}
                        controllersByType={controllersByType}
                        templatesByType={templatesByType}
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