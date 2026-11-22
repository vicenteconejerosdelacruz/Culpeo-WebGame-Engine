import { useEffect, useState } from "react";

function FolderBranch({ folder, selectedId, onSelect, expandedPaths, onToggleFolder }) {
    const isExpanded = expandedPaths.has(folder.path);
    const hasChildren = folder.folders.length > 0 || folder.objects.length > 0;

    return (
        <div className="tree-branch">
            <button
                type="button"
                className="tree-row tree-folder-row"
                onClick={() => onToggleFolder(folder.path)}
                aria-expanded={isExpanded}
            >
                <span className="tree-caret">{hasChildren ? (isExpanded ? "▾" : "▸") : " "}</span>
                <span className="tree-icon" aria-hidden="true">{isExpanded ? "📂" : "📁"}</span>
                <span className="tree-label">{folder.name}</span>
            </button>

            {isExpanded && (
                <div className="tree-children">
                    {folder.folders.map((subFolder) => (
                        <FolderBranch
                            key={subFolder.id}
                            folder={subFolder}
                            selectedId={selectedId}
                            onSelect={onSelect}
                            expandedPaths={expandedPaths}
                            onToggleFolder={onToggleFolder}
                        />
                    ))}

                    {folder.objects.map((obj) => {
                        const isSelected = obj.id === selectedId;
                        return (
                            <button
                                key={obj.id}
                                type="button"
                                className={`tree-row tree-object-row ${isSelected ? "selected" : ""} ${obj.active === false ? "inactive" : ""}`}
                                onClick={() => onSelect?.(obj)}
                                title={obj.fullPath}
                            >
                                <span className="tree-caret" />
                                <span className="tree-icon" aria-hidden="true">🧊</span>
                                <span className="tree-label">{obj.name}</span>
                            </button>
                        );
                    })}
                </div>
            )}
        </div>
    );
}

export function SceneTree({ tree, selectedId, onSelect }) {
    const [expandedPaths, setExpandedPaths] = useState(() => new Set());

    // Expande carpetas de primer nivel automáticamente cuando llega una jerarquía nueva
    useEffect(() => {
        if (!tree?.folders?.length) return;
        setExpandedPaths((prev) => {
            if (prev.size > 0) return prev;
            const next = new Set(prev);
            for (const f of tree.folders) {
                next.add(f.path);
            }
            return next;
        });
    }, [tree]);

    const handleToggleFolder = (path) => {
        setExpandedPaths((prev) => {
            const next = new Set(prev);
            if (next.has(path)) {
                next.delete(path);
            } else {
                next.add(path);
            }
            return next;
        });
    };

    const isEmpty = (!tree?.folders || tree.folders.length === 0) && (!tree?.objects || tree.objects.length === 0);

    if (isEmpty) {
        return <div className="panel-empty">No hay objetos en la escena</div>;
    }

    return (
        <div className="scene-tree" role="tree" aria-label="Scene Objects">
            {tree.folders.map((folder) => (
                <FolderBranch
                    key={folder.id}
                    folder={folder}
                    selectedId={selectedId}
                    onSelect={onSelect}
                    expandedPaths={expandedPaths}
                    onToggleFolder={handleToggleFolder}
                />
            ))}

            {tree.objects.map((obj) => {
                const isSelected = obj.id === selectedId;
                return (
                    <button
                        key={obj.id}
                        type="button"
                        className={`tree-row tree-object-row ${isSelected ? "selected" : ""} ${obj.active === false ? "inactive" : ""}`}
                        onClick={() => onSelect?.(obj)}
                        title={obj.fullPath}
                    >
                        <span className="tree-caret" />
                        <span className="tree-icon" aria-hidden="true">🧊</span>
                        <span className="tree-label">{obj.name}</span>
                    </button>
                );
            })}
        </div>
    );
}