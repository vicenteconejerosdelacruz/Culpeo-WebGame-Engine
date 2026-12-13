import { useEffect, useRef, useState } from "react";

function buildFullPath(folderPath, name) {
    const cleanName = name.trim();
    const cleanFolder = (folderPath ?? "").trim().replace(/^\/+|\/+$/g, "");
    return cleanFolder ? `${cleanFolder}/${cleanName}` : cleanName;
}

function PendingObjectRow({ initialName = "sceneObject", onCommit, onCancel }) {
    const [value, setValue] = useState(initialName);
    const inputRef = useRef(null);
    const resolvedRef = useRef(false);

    useEffect(() => {
        const el = inputRef.current;
        if (!el) return;
        el.focus();
        el.select();
    }, []);

    const confirm = () => {
        if (resolvedRef.current) return;
        resolvedRef.current = true;
        const trimmed = value.trim();
        if (!trimmed) {
            onCancel();
            return;
        }
        onCommit(trimmed);
    };

    const cancel = () => {
        if (resolvedRef.current) return;
        resolvedRef.current = true;
        onCancel();
    };

    const handleKeyDown = (e) => {
        e.stopPropagation();
        if (e.key === "Enter") {
            e.preventDefault();
            confirm();
        } else if (e.key === "Escape") {
            e.preventDefault();
            cancel();
        }
    };

    return (
        <div className="tree-row tree-object-row tree-pending-row">
            <span className="tree-caret" />
            <span className="tree-icon" aria-hidden="true">🧊</span>
            <input
                ref={inputRef}
                type="text"
                className="tree-inline-input"
                value={value}
                onChange={(e) => setValue(e.target.value)}
                onKeyDown={handleKeyDown}
                onBlur={confirm}
                onClick={(e) => e.stopPropagation()}
                onContextMenu={(e) => {
                    e.preventDefault();
                    e.stopPropagation();
                }}
                aria-label="Nuevo nombre de objeto"
            />
        </div>
    );
}

function FolderBranch({
    folder,
    selectedId,
    onSelect,
    onContextMenuItem,
    expandedPaths,
    onToggleFolder,
    pendingCreate,
    onCommitPending,
    onCancelPending,
}) {
    const isExpanded = expandedPaths.has(folder.path);
    const hasChildren = folder.folders.length > 0 || folder.objects.length > 0;
    const hasPendingHere = pendingCreate && pendingCreate.folderPath === folder.path;

    return (
        <div className="tree-branch">
            <button
                type="button"
                className="tree-row tree-folder-row"
                onClick={() => onToggleFolder(folder.path)}
                onContextMenu={(e) => {
                    e.preventDefault();
                    e.stopPropagation();
                    onContextMenuItem?.(e, { type: "folder", folder });
                }}
                aria-expanded={isExpanded}
            >
                <span className="tree-caret">{hasChildren || hasPendingHere ? (isExpanded ? "▾" : "▸") : " "}</span>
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
                            onContextMenuItem={onContextMenuItem}
                            expandedPaths={expandedPaths}
                            onToggleFolder={onToggleFolder}
                            pendingCreate={pendingCreate}
                            onCommitPending={onCommitPending}
                            onCancelPending={onCancelPending}
                        />
                    ))}

                    {hasPendingHere && (
                        <PendingObjectRow
                            key={`pending-${folder.path}`}
                            initialName={pendingCreate.name}
                            onCommit={(newName) => onCommitPending(folder.path, newName)}
                            onCancel={onCancelPending}
                        />
                    )}

                    {folder.objects.map((obj) => {
                        const isSelected = obj.id === selectedId;
                        return (
                            <button
                                key={obj.id}
                                type="button"
                                className={`tree-row tree-object-row ${isSelected ? "selected" : ""} ${obj.active === false ? "inactive" : ""}`}
                                onClick={() => onSelect?.(obj)}
                                onContextMenu={(e) => {
                                    e.preventDefault();
                                    e.stopPropagation();
                                    onContextMenuItem?.(e, { type: "object", object: obj, folder });
                                }}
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

export function SceneTree({ tree, selectedId, onSelect, onCreateObject }) {
    const [expandedPaths, setExpandedPaths] = useState(() => new Set());
    const [contextMenu, setContextMenu] = useState(null); // { x, y, target }
    const [pendingCreate, setPendingCreate] = useState(null); // { folderPath: string | undefined, name: string }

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

    useEffect(() => {
        if (!contextMenu) return;

        const handleClose = () => setContextMenu(null);
        const handleKeyDown = (e) => {
            if (e.key === "Escape") {
                setContextMenu(null);
            }
        };

        window.addEventListener("click", handleClose);
        window.addEventListener("contextmenu", handleClose);
        window.addEventListener("keydown", handleKeyDown);
        return () => {
            window.removeEventListener("click", handleClose);
            window.removeEventListener("contextmenu", handleClose);
            window.removeEventListener("keydown", handleKeyDown);
        };
    }, [contextMenu]);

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

    const openContextMenuAt = (e, target) => {
        e.preventDefault();
        e.stopPropagation();
        setContextMenu({
            x: e.clientX,
            y: e.clientY,
            target,
        });
    };

    const triggerCreate = (folderPath) => {
        setContextMenu(null);
        if (folderPath) {
            setExpandedPaths((prev) => {
                const next = new Set(prev);
                next.add(folderPath);
                return next;
            });
        }
        setPendingCreate({
            folderPath,
            name: "sceneObject",
        });
    };

    const handleCommitPending = (folderPath, name) => {
        const fullPath = buildFullPath(folderPath, name);
        setPendingCreate(null);
        // CreateSceneObject(fullPath);
        // onCreateObject?.(fullPath, folderPath);
        onCreateObject?.(fullPath)
    };

    const handleCancelPending = () => {
        setPendingCreate(null);
    };

    const isEmpty =
        (!tree?.folders || tree.folders.length === 0) &&
        (!tree?.objects || tree.objects.length === 0) &&
        !pendingCreate;
    const target = contextMenu?.target ?? { type: "root" };
    const hasPendingInRoot = pendingCreate && !pendingCreate.folderPath;

    return (
        <div
            className="scene-tree scene-tree--fill"
            role="tree"
            aria-label="Scene Objects"
            onContextMenu={(e) => openContextMenuAt(e, { type: "root" })}
        >
            {isEmpty ? (
                <div className="panel-empty">No hay objetos en la escena</div>
            ) : (
                <>
                    {tree.folders.map((folder) => (
                        <FolderBranch
                            key={folder.id}
                            folder={folder}
                            selectedId={selectedId}
                            onSelect={onSelect}
                            onContextMenuItem={openContextMenuAt}
                            expandedPaths={expandedPaths}
                            onToggleFolder={handleToggleFolder}
                            pendingCreate={pendingCreate}
                            onCommitPending={handleCommitPending}
                            onCancelPending={handleCancelPending}
                        />
                    ))}

                    {hasPendingInRoot && (
                        <PendingObjectRow
                            key="pending-root"
                            initialName={pendingCreate.name}
                            onCommit={(newName) => handleCommitPending(undefined, newName)}
                            onCancel={handleCancelPending}
                        />
                    )}

                    {tree.objects.map((obj) => {
                        const isSelected = obj.id === selectedId;
                        return (
                            <button
                                key={obj.id}
                                type="button"
                                className={`tree-row tree-object-row ${isSelected ? "selected" : ""} ${obj.active === false ? "inactive" : ""}`}
                                onClick={() => onSelect?.(obj)}
                                onContextMenu={(e) => openContextMenuAt(e, { type: "object", object: obj })}
                                title={obj.fullPath}
                            >
                                <span className="tree-caret" />
                                <span className="tree-icon" aria-hidden="true">🧊</span>
                                <span className="tree-label">{obj.name}</span>
                            </button>
                        );
                    })}
                </>
            )}

            {contextMenu && (
                <div
                    className="tree-context-menu"
                    role="menu"
                    style={{ top: `${contextMenu.y}px`, left: `${contextMenu.x}px` }}
                    onClick={(e) => e.stopPropagation()}
                >
                    {target.type === "folder" && (
                        <button
                            type="button"
                            role="menuitem"
                            className="tree-context-menu-item"
                            onClick={() => triggerCreate(target.folder.path)}
                        >
                            + Create object in "{target.folder.name}"
                        </button>
                    )}

                    {target.type === "object" && (
                        <button
                            type="button"
                            role="menuitem"
                            className="tree-context-menu-item"
                            onClick={() => triggerCreate(target.folder?.path)}
                        >
                            + Create object in "{target.folder?.path ?? "root"}"
                        </button>
                    )}

                    <button
                        type="button"
                        role="menuitem"
                        className="tree-context-menu-item"
                        onClick={() => triggerCreate()}
                    >
                        + Create object in the root
                    </button>
                </div>
            )}
        </div>
    );
}