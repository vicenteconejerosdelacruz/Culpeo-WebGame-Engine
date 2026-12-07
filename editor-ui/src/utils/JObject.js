export function getObjectKey(obj) {
    if (!obj || typeof obj !== "object") return null;
    return obj.uuid ?? obj.id ?? obj.fullPath ?? obj.name ?? null;
}

export function patchJObject(obj, patch) {
    if (!obj || typeof obj !== "object" || !patch || typeof patch !== "object") {
        return;
    }

    const isPlainObject = (v) => v !== null && typeof v === "object" && !Array.isArray(v);

    for (const [key, value] of Object.entries(patch)) {
        if (isPlainObject(value)) {
            if (!isPlainObject(obj[key])) {
                obj[key] = {};
            }
            patchJObject(obj[key], value);
        } else {
            obj[key] = value;
        }
    }
}