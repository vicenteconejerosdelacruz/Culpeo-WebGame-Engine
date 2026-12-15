import { attributesMap } from "./AttributeEditors";

export const hiddenAttributes = new Set([
    "jedv_t_hidden",
]);

/**
 * Renderiza la lista de atributos de un objeto o controller a partir de su arreglo `_meta`.
 *
 * @param {Object} targetObj - Objeto o controller con propiedad `_meta`
 * @param {Function} onAttributeChange - Callback `(targetObj, attrMeta, newValue, path) => void`
 * @param {string[]} path - Ruta de claves desde el objeto raíz (ej. ["controllers", "RigidBody"])
 */
export function drawAttributes(
    targetObj,
    onAttributeChange,
    path = [],
    editorData = { sceneHierarchy: null, templates: [] },
    onAddController,
    onDeleteController,
    gameControllers,
    controllersByType,
    templatesByType
    ) {
    const meta = Array.isArray(targetObj?._meta) ? targetObj._meta : [];
    const { sceneHierarchy = null, templates = [] } = editorData ?? {};

    return meta
        .filter((att) => att && !hiddenAttributes.has(att.type))
        .filter((att) => attributesMap.has(att.type))
        .map((att) => {
            const renderer = attributesMap.get(att.type);
            const currentValue = targetObj[att.name];
            const attrPath = [...path, att.name];

            return (
                <li key={attrPath.join("/")} className="object-attribute-row">
                    <span className="attr-key">{att.name}</span>
                    <div className="attr-val">
                        {renderer({
                            value: currentValue,
                            attrMeta: att,
                            attName: att.name,
                            object: targetObj,
                            path: attrPath,
                            sceneHierarchy,
                            templates,
                            editorData: { sceneHierarchy, templates },
                            onCommit: (obj, attName, newValue, nestedPath = attrPath) => {
                                onAttributeChange?.(obj, attName, newValue, nestedPath);
                            },
                            onAddController,
                            onDeleteController,
                            gameControllers,
                            controllersByType,
                            templatesByType,
                        })}
                    </div>
                </li>
            );
        });
}