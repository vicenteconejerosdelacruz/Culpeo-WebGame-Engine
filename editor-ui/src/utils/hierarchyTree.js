/**
 * Convierte un arreglo de objetos de escena en un árbol tipo sistema de archivos.
 * Soporta nombres con rutas tipo "Folder/Subfolder/ObjectName" o "Folder\Subfolder\ObjectName".
 *
 * @param {Array<Object|string>} items
 * @returns {{ folders: Array, objects: Array }}
 */
export function buildHierarchyTree(items) {
    const root = {
        id: "__root__",
        name: "Root",
        path: "",
        folders: new Map(),
        objects: [],
    };

    if (!Array.isArray(items)) {
        return { folders: [], objects: [] };
    }

    items.forEach((rawItem, index) => {
        const isString = typeof rawItem === "string";
        const fullName = isString ? rawItem : (rawItem?.name ?? `Object_${index}`);
        const normalizedPath = String(fullName).replace(/\\/g, "/");
        const parts = normalizedPath.split("/").filter(Boolean);

        if (parts.length === 0) return;

        const leafName = parts[parts.length - 1];
        const folderParts = parts.slice(0, -1);

        let currentFolder = root;
        let currentPath = "";

        for (const folderName of folderParts) {
            currentPath = currentPath ? `${currentPath}/${folderName}` : folderName;

            if (!currentFolder.folders.has(folderName)) {
                currentFolder.folders.set(folderName, {
                    id: `folder:${currentPath}`,
                    name: folderName,
                    path: currentPath,
                    folders: new Map(),
                    objects: [],
                });
            }
            currentFolder = currentFolder.folders.get(folderName);
        }

        const itemId = !isString && rawItem?.id != null
            ? rawItem.id
            : `obj:${normalizedPath}#${index}`;

        currentFolder.objects.push({
            ...(isString ? {} : rawItem),
            id: itemId,
            name: leafName,
            fullPath: normalizedPath,
            active: isString ? true : (rawItem?.active ?? true),
        });
    });

    function finalizeNode(folderNode) {
        const sortedFolders = Array.from(folderNode.folders.values())
            .sort((a, b) => a.name.localeCompare(b.name))
            .map(finalizeNode);

        const sortedObjects = [...folderNode.objects]
            .sort((a, b) => a.name.localeCompare(b.name));

        return {
            id: folderNode.id,
            name: folderNode.name,
            path: folderNode.path,
            folders: sortedFolders,
            objects: sortedObjects,
        };
    }

    const finalized = finalizeNode(root);
    return {
        folders: finalized.folders,
        objects: finalized.objects,
    };
}