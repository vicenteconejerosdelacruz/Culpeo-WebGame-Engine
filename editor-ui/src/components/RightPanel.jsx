import { useMemo, useState } from "react";
import { buildHierarchyTree } from "../utils/hierarchyTree";
import { SceneTree } from "./SceneTree";

export function RightPanel({
    sceneObjects = [],
    templates = [],
    selectedObjectId,
    onSelectObject,
    onInstantiateTemplate,
}) {
    const [selectedTemplateId, setSelectedTemplateId] = useState(null);

    const hierarchyTree = useMemo(
        () => buildHierarchyTree(sceneObjects),
        [sceneObjects]
    );

    const handleSelectObject = (obj) => {
        onSelectObject?.(obj);
    };

    const handleTemplateClick = (tpl) => {
        setSelectedTemplateId(tpl.id ?? tpl.name);
    };

    const handleTemplateDoubleClick = (tpl) => {
        onInstantiateTemplate?.(tpl);
    };

    return (
        <aside className="right-panel">
            {/* Subpanel superior: Objetos de la escena */}
            <section className="subpanel subpanel-scene" aria-label="Scene Objects">
                <header className="subpanel-header">
                    <span className="subpanel-title">Scene Objects</span>
                    <span className="subpanel-count">{sceneObjects.length}</span>
                </header>
                <div className="subpanel-body">
                    <SceneTree
                        tree={hierarchyTree}
                        selectedId={selectedObjectId}
                        onSelect={handleSelectObject}
                    />
                </div>
            </section>

            {/* Subpanel inferior: Templates del proyecto */}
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
                                            onDoubleClick={() => handleTemplateDoubleClick(typeof tpl === "string" ? { id, name } : tpl)}
                                            title="Clic para seleccionar · Doble clic para instanciar"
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
        </aside>
    );
}