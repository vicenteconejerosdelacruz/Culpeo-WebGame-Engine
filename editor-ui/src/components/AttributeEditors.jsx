import { useEffect, useRef, useState, useMemo } from "react";
import { drawAttributes } from "./drawAttributes";

const AXES = ["X", "Y", "Z"];

const PARTIAL_FLOAT_REGEX = /^-?(?:\d+\.?\d*|\.\d*)$/;

const DEFAULT_PERSPECTIVE = {
    farZ: 30.0,
    fovAngleY: 90.0,
    nearZ: 0.0001,
};

const DEFAULT_ORTHOGRAPHIC = {
    farZ: 1000.0,
    nearZ: 0.009999999776482582,
    viewBottom: 0,
    viewLeft: 1000,
    viewRight: 0,
    viewTop: 1000,
};

const PERSPECTIVE_FIELDS = [
    { key: "nearZ", label: "nearZ" },
    { key: "farZ", label: "farZ" },
    { key: "fovAngleY", label: "fovAngleY" },
];

const ORTHOGRAPHIC_FIELDS = [
    { key: "nearZ", label: "nearZ" },
    { key: "farZ", label: "farZ" },
    { key: "viewLeft", label: "viewLeft" },
    { key: "viewRight", label: "viewRight" },
    { key: "viewTop", label: "viewTop" },
    { key: "viewBottom", label: "viewBottom" },
];

const LIGHT_TYPES = ["Ambient", "Directional", "Spot", "Point"];

const DEFAULT_LIGHT_DATA = {
    lightType: "Point",
    color: [1, 1, 1],
    brightness: 1,
    position: [0, 0, 0],
    rotation: [0, 0, 0],
    attenuation: [1, 0.09, 0.032],
    coneAngle: 45,
    hasShadowMaps: false,
    shadowMapSize: 1024,
    nearZ: 0.1,
    farZ: 100,
    zBias: 0.0005,
};

const TEMPLATES_TYPES = [
    "Textures",
    "HtmlUIs", 
    "Sounds",
    "Shaders", 
    "RenderPass",
    "Molds",
    "Model3Ds",
    "Materials"
]

function generateFallbackObjectName() {
    const randomNum = Math.floor(Math.random() * 1000);
    const padded = String(randomNum).padStart(3, "0");
    return `object_${padded}`;
}

export function handleBackspaceFallback(e, currentText, commitDraft, transformNextText = (s) => s) {
    if (e.key !== "Backspace" || !e.defaultPrevented) {
        return;
    }

    const input = e.currentTarget;
    const start = input.selectionStart ?? currentText.length;
    const end = input.selectionEnd ?? start;

    let nextText = currentText;
    let nextCaret = start;

    if (start !== end) {
        nextText = currentText.slice(0, start) + currentText.slice(end);
        nextCaret = start;
    } else if (start > 0) {
        nextText = currentText.slice(0, start - 1) + currentText.slice(start);
        nextCaret = start - 1;
    } else {
        return;
    }

    const sanitizedText = transformNextText(nextText);
    if (sanitizedText === null || sanitizedText === undefined) {
        return;
    }

    commitDraft(sanitizedText);

    requestAnimationFrame(() => {
        if (document.activeElement === input) {
            input.setSelectionRange(nextCaret, nextCaret);
        }
    });
}

function SoNameEditor({ object, attName, value, onCommit }) {
    const normalizedValue = value ?? "";
    const [draft, setDraft] = useState(normalizedValue);
    const isFocusedRef = useRef(false);
    const draftRef = useRef(draft);
    const lastCommittedRef = useRef(normalizedValue);

    draftRef.current = draft;

    useEffect(() => {
        if (normalizedValue !== "") {
            lastCommittedRef.current = normalizedValue;
        }
        if (isFocusedRef.current) return;
        setDraft(normalizedValue);
    }, [normalizedValue]);

    const commitIfChanged = (candidateValue) => {
        if (candidateValue === "") return;
        if (candidateValue !== lastCommittedRef.current) {
            lastCommittedRef.current = candidateValue;
            onCommit?.(object, attName, candidateValue);
        }
    };

    const handleLiveChange = (nextText) => {
        draftRef.current = nextText;
        setDraft(nextText);
        commitIfChanged(nextText);
    };

    const ensureNonEmptyOnFinish = () => {
        const current = draftRef.current;
        if (current.trim() === "") {
            const fallbackName = generateFallbackObjectName();
            draftRef.current = fallbackName;
            setDraft(fallbackName);
            commitIfChanged(fallbackName);
            return;
        }
        commitIfChanged(current);
    };

    const handleFocus = () => {
        isFocusedRef.current = true;
    };

    const handleBlur = () => {
        isFocusedRef.current = false;
        ensureNonEmptyOnFinish();
    };

    const handleKeyDown = (e) => {
        if (["Backspace", "Delete", "Enter", "Escape"].includes(e.key)) {
            e.stopPropagation();
        }

        if (e.key === "Enter") {
            e.preventDefault();
            ensureNonEmptyOnFinish();
            e.currentTarget.blur();
        } else if (e.key === "Escape") {
            e.preventDefault();
            const restoreValue =
                normalizedValue !== ""
                    ? normalizedValue
                    : lastCommittedRef.current !== ""
                    ? lastCommittedRef.current
                    : generateFallbackObjectName();

            isFocusedRef.current = false;
            draftRef.current = restoreValue;
            setDraft(restoreValue);
            commitIfChanged(restoreValue);
            e.currentTarget.blur();
        }
    };

    return (
        <input
            type="text"
            className="attr-input"
            value={draft}
            onFocus={handleFocus}
            onChange={(e) => handleLiveChange(e.target.value)}
            onBlur={handleBlur}
            onKeyDownCapture={(e) => {
                handleBackspaceFallback(e, draftRef.current, handleLiveChange);
            }}
            onKeyDown={handleKeyDown}
            spellCheck={false}
            autoComplete="off"
        />
    );
}

function normalizeFloat3(raw) {
    if (Array.isArray(raw)) {
        return [
            Number.isFinite(Number(raw[0])) ? Number(raw[0]) : 0,
            Number.isFinite(Number(raw[1])) ? Number(raw[1]) : 0,
            Number.isFinite(Number(raw[2])) ? Number(raw[2]) : 0,
        ];
    }
    if (raw && typeof raw === "object") {
        return [
            Number.isFinite(Number(raw.x)) ? Number(raw.x) : 0,
            Number.isFinite(Number(raw.y)) ? Number(raw.y) : 0,
            Number.isFinite(Number(raw.z)) ? Number(raw.z) : 0,
        ];
    }
    return [0, 0, 0];
}

function formatAxisString(num) {
    return Number.isFinite(num) ? String(Number(num.toFixed(4))) : "0";
}

function Float3Editor({ object, attName, value, onCommit }) {
    const isObjectFormat = Boolean(value && typeof value === "object" && !Array.isArray(value));
    const baseVec = normalizeFloat3(value);

    const [drafts, setDrafts] = useState(() => baseVec.map(formatAxisString));
    const focusedAxisRef = useRef(null);
    const draftsRef = useRef(drafts);
    const lastCommittedVecRef = useRef([...baseVec]);

    draftsRef.current = drafts;

    const buildPayload = (vec) =>
        isObjectFormat ? { x: vec[0], y: vec[1], z: vec[2] } : vec;

    useEffect(() => {
        const nextBase = normalizeFloat3(value);
        lastCommittedVecRef.current = [...nextBase];

        setDrafts((prev) =>
            prev.map((currentDraft, idx) => {
                if (focusedAxisRef.current === idx) {
                    return currentDraft;
                }
                return formatAxisString(nextBase[idx]);
            })
        );
    }, [value?.[0], value?.[1], value?.[2], value?.x, value?.y, value?.z, value]);

    const tryImmediateCommit = (index, rawText) => {
        const trimmed = rawText.trim();
        // No forzar commit mientras está vacío o en un estado decimal/signo incompleto
        if (
            trimmed === "" ||
            trimmed === "-" ||
            trimmed === "." ||
            trimmed === "-." ||
            trimmed.endsWith(".")
        ) {
            return;
        }

        const parsed = parseFloat(trimmed);
        if (!Number.isFinite(parsed)) {
            return;
        }

        if (parsed !== lastCommittedVecRef.current[index]) {
            const nextVec = [...lastCommittedVecRef.current];
            nextVec[index] = parsed;
            lastCommittedVecRef.current = nextVec;
            onCommit?.(object, attName, buildPayload(nextVec));
        }
    };

    const handleAxisLiveChange = (index, nextText) => {
        const sanitized = nextText.replace(",", ".");
        if (sanitized !== "" && !PARTIAL_FLOAT_REGEX.test(sanitized)) {
            return;
        }

        // Si el texto queda vacío, reemplaza por "0"
        const effectiveText = sanitized === "" ? "0" : sanitized;

        const nextDrafts = [...draftsRef.current];
        nextDrafts[index] = effectiveText;
        draftsRef.current = nextDrafts;
        setDrafts(nextDrafts);

        tryImmediateCommit(index, effectiveText);
    };

    const finalizeAxis = (index) => {
        const rawStr = (draftsRef.current[index] ?? "").trim();
        const parsed = parseFloat(rawStr);
        const finalNum = rawStr === "" ? 0 : Number.isFinite(parsed) ? parsed : 0;

        const formatted = formatAxisString(finalNum);
        const nextDrafts = [...draftsRef.current];
        nextDrafts[index] = formatted;
        draftsRef.current = nextDrafts;
        setDrafts(nextDrafts);

        if (finalNum !== lastCommittedVecRef.current[index]) {
            const nextVec = [...lastCommittedVecRef.current];
            nextVec[index] = finalNum;
            lastCommittedVecRef.current = nextVec;
            onCommit?.(object, attName, buildPayload(nextVec));
        }
    };

    const handleAxisFocus = (index) => {
        focusedAxisRef.current = index;
    };

    const handleAxisBlur = (index) => {
        if (focusedAxisRef.current === index) {
            focusedAxisRef.current = null;
        }
        finalizeAxis(index);
    };

    const handleKeyDown = (e, index) => {
        if (["Backspace", "Delete", "Enter", "Escape"].includes(e.key)) {
            e.stopPropagation();
        }

        if (e.key === "Enter") {
            e.preventDefault();
            finalizeAxis(index);
            e.currentTarget.blur();
        } else if (e.key === "Escape") {
            e.preventDefault();
            const resetNum = baseVec[index];
            const resetStr = formatAxisString(resetNum);

            const nextDrafts = [...draftsRef.current];
            nextDrafts[index] = resetStr;
            draftsRef.current = nextDrafts;
            setDrafts(nextDrafts);

            if (resetNum !== lastCommittedVecRef.current[index]) {
                const nextVec = [...lastCommittedVecRef.current];
                nextVec[index] = resetNum;
                lastCommittedVecRef.current = nextVec;
                onCommit?.(object, attName, buildPayload(nextVec));
            }

            focusedAxisRef.current = null;
            e.currentTarget.blur();
        }
    };

    return (
        <div className="float3-editor" role="group" aria-label="Vector 3D">
            {AXES.map((axisLabel, idx) => (
                <label key={axisLabel} className={`float3-axis axis-${axisLabel.toLowerCase()}`}>
                    <span className="float3-axis-tag">{axisLabel}</span>
                    <input
                        type="text"
                        inputMode="decimal"
                        className="attr-input float3-input"
                        value={drafts[idx]}
                        onFocus={() => handleAxisFocus(idx)}
                        onChange={(e) => handleAxisLiveChange(idx, e.target.value)}
                        onBlur={() => handleAxisBlur(idx)}
                        onKeyDownCapture={(e) => {
                            handleBackspaceFallback(
                                e,
                                draftsRef.current[idx] ?? "",
                                (nextText) => handleAxisLiveChange(idx, nextText)
                            );
                        }}
                        onKeyDown={(e) => handleKeyDown(e, idx)}
                        spellCheck={false}
                        autoComplete="off"
                    />
                </label>
            ))}
        </div>
    );
}

function normalizeFloat3Angle(raw) {
    if (Array.isArray(raw)) {
        return [
            Number.isFinite(Number(raw[0])) ? Number(raw[0]) : 0,
            Number.isFinite(Number(raw[1])) ? Number(raw[1]) : 0,
            Number.isFinite(Number(raw[2])) ? Number(raw[2]) : 0,
        ];
    }
    if (raw && typeof raw === "object") {
        return [
            Number.isFinite(Number(raw.x)) ? Number(raw.x) : 0,
            Number.isFinite(Number(raw.y)) ? Number(raw.y) : 0,
            Number.isFinite(Number(raw.z)) ? Number(raw.z) : 0,
        ];
    }
    return [0, 0, 0];
}

function formatAngleString(num) {
    return Number.isFinite(num) ? String(Number(num.toFixed(3))) : "0";
}

function Float3AngleEditor({ object, attName, value, onCommit }) {
    const isObjectFormat = Boolean(value && typeof value === "object" && !Array.isArray(value));
    const baseAngles = normalizeFloat3Angle(value);
    const valX = baseAngles[0];
    const valY = baseAngles[1];
    const valZ = baseAngles[2];

    const [drafts, setDrafts] = useState(() => baseAngles.map(formatAngleString));
    const focusedAxisRef = useRef(null);
    const draftsRef = useRef(drafts);
    const lastCommittedAnglesRef = useRef([valX, valY, valZ]);

    draftsRef.current = drafts;

    const buildPayload = (angles) =>
        isObjectFormat
            ? { x: angles[0], y: angles[1], z: angles[2] }
            : [angles[0], angles[1], angles[2]];

    useEffect(() => {
        lastCommittedAnglesRef.current = [valX, valY, valZ];

        setDrafts((prev) => {
            const nextVals = [valX, valY, valZ];
            return prev.map((currentDraft, idx) => {
                if (focusedAxisRef.current === idx) {
                    return currentDraft;
                }
                return formatAngleString(nextVals[idx]);
            });
        });
    }, [valX, valY, valZ]);

    const tryImmediateCommit = (index, rawText) => {
        const trimmed = rawText.trim();
        if (
            trimmed === "" ||
            trimmed === "-" ||
            trimmed === "." ||
            trimmed === "-." ||
            trimmed.endsWith(".")
        ) {
            return;
        }

        const parsed = parseFloat(trimmed);
        if (!Number.isFinite(parsed)) {
            return;
        }

        if (parsed !== lastCommittedAnglesRef.current[index]) {
            const nextAngles = [...lastCommittedAnglesRef.current];
            nextAngles[index] = parsed;
            lastCommittedAnglesRef.current = nextAngles;
            onCommit?.(object, attName, buildPayload(nextAngles));
        }
    };

    const handleAxisLiveChange = (index, nextText) => {
        const sanitized = nextText.replace(",", ".");
        if (sanitized !== "" && !PARTIAL_FLOAT_REGEX.test(sanitized)) {
            return;
        }

        const effectiveText = sanitized === "" ? "0" : sanitized;

        const nextDrafts = [...draftsRef.current];
        nextDrafts[index] = effectiveText;
        draftsRef.current = nextDrafts;
        setDrafts(nextDrafts);

        tryImmediateCommit(index, effectiveText);
    };

    const finalizeAxis = (index) => {
        const rawStr = (draftsRef.current[index] ?? "").trim();
        const parsed = parseFloat(rawStr);
        const finalNum = rawStr === "" ? 0 : Number.isFinite(parsed) ? parsed : 0;

        const formatted = formatAngleString(finalNum);
        const nextDrafts = [...draftsRef.current];
        nextDrafts[index] = formatted;
        draftsRef.current = nextDrafts;
        setDrafts(nextDrafts);

        if (finalNum !== lastCommittedAnglesRef.current[index]) {
            const nextAngles = [...lastCommittedAnglesRef.current];
            nextAngles[index] = finalNum;
            lastCommittedAnglesRef.current = nextAngles;
            onCommit?.(object, attName, buildPayload(nextAngles));
        }
    };

    const handleAxisFocus = (index) => {
        focusedAxisRef.current = index;
    };

    const handleAxisBlur = (index) => {
        if (focusedAxisRef.current === index) {
            focusedAxisRef.current = null;
        }
        finalizeAxis(index);
    };

    const handleKeyDown = (e, index) => {
        if (["Backspace", "Delete", "Enter", "Escape"].includes(e.key)) {
            e.stopPropagation();
        }

        if (e.key === "Enter") {
            e.preventDefault();
            finalizeAxis(index);
            e.currentTarget.blur();
        } else if (e.key === "Escape") {
            e.preventDefault();
            const resetNum = [valX, valY, valZ][index];
            const resetStr = formatAngleString(resetNum);

            const nextDrafts = [...draftsRef.current];
            nextDrafts[index] = resetStr;
            draftsRef.current = nextDrafts;
            setDrafts(nextDrafts);

            if (resetNum !== lastCommittedAnglesRef.current[index]) {
                const nextAngles = [...lastCommittedAnglesRef.current];
                nextAngles[index] = resetNum;
                lastCommittedAnglesRef.current = nextAngles;
                onCommit?.(object, attName, buildPayload(nextAngles));
            }

            focusedAxisRef.current = null;
            e.currentTarget.blur();
        }
    };

    return (
        <div className="float3-editor float3-angle-editor" role="group" aria-label="Ángulos 3D">
            {AXES.map((axisLabel, idx) => (
                <label key={axisLabel} className={`float3-axis axis-${axisLabel.toLowerCase()}`}>
                    <span className="float3-axis-tag">{axisLabel}°</span>
                    <input
                        type="text"
                        inputMode="decimal"
                        className="attr-input float3-input"
                        value={drafts[idx]}
                        onFocus={() => handleAxisFocus(idx)}
                        onChange={(e) => handleAxisLiveChange(idx, e.target.value)}
                        onBlur={() => handleAxisBlur(idx)}
                        onKeyDownCapture={(e) => {
                            handleBackspaceFallback(
                                e,
                                draftsRef.current[idx] ?? "",
                                (nextText) => handleAxisLiveChange(idx, nextText)
                            );
                        }}
                        onKeyDown={(e) => handleKeyDown(e, idx)}
                        spellCheck={false}
                        autoComplete="off"
                    />
                </label>
            ))}
        </div>
    );
}

function ControllerEntry({ controllerName, controllerObj, path, editorData, onCommit, onAddController, onDeleteController, gameControllers, controllersByType,templatesByType }) {
    const [isOpen, setIsOpen] = useState(true);
    const entryPath = [...path, controllerName];

    const handleNestedCommit = (_targetObj, _att, newValue, nestedPath) => {
        onCommit?.(_targetObj, _att, newValue, nestedPath);
    };

    if (!controllerObj || typeof controllerObj !== "object") {
        return (
            <div className="controller-card">
                <div className="controller-header">
                    <span className="controller-title">{controllerName}</span>
                </div>
                <div className="controller-body">
                    <span className="attr-val">{String(controllerObj)}</span>
                </div>
            </div>
        );
    }

    return (
        <div className="controller-card">
            <div className="controller-header">
                <button
                    type="button"
                    className="controller-toggle"
                    onClick={() => setIsOpen((prev) => !prev)}
                    aria-expanded={isOpen}
                >
                    <span className="tree-caret">{isOpen ? "▾" : "▸"}</span>
                    <span className="controller-title">{controllerName}</span>
                </button>
                <button
                    type="button"
                    className="controller-delete-btn"
                    title="Eliminar controller"
                    aria-label={`Eliminar ${controllerName}`}
                    onClick={(e) => {
                        e.stopPropagation();
                        onDeleteController(controllerObj.uuid);
                    }}
                >
                    ×
                </button>
            </div>

            {isOpen && (
                <ul className="object-attributes-list controller-body">
                    {drawAttributes(
                        controllerObj,
                        handleNestedCommit,
                        entryPath,
                        editorData,
                        onAddController,
                        onDeleteController,
                        gameControllers,
                        controllersByType,
                        templatesByType
                    )}
                </ul>
            )}
        </div>
    );
}

function ControllerMapEditor({
    object,
    value,
    path = [],
    editorData,
    onCommit,
    onAddController,
    onDeleteController,
    gameControllers,
    controllersByType,
    templatesByType,
}) {
    const mapObj = value && typeof value === "object" && !Array.isArray(value) ? value : {};
    const entries = Object.entries(mapObj);

    const existingNames = useMemo(
        () => new Set(entries.map(([name]) => name)),
        [entries]
    );

    const availableControllers = useMemo(() => {
        const list = Array.isArray(gameControllers) ? gameControllers : [];
        const seen = new Set();
        return list.filter((name) => {
            if (typeof name !== "string" || !name.trim()) return false;
            if (existingNames.has(name) || seen.has(name)) return false;
            seen.add(name);
            return true;
        });
    }, [gameControllers, existingNames]);

    const [selectedController, setSelectedController] = useState("");

    useEffect(() => {
        if (availableControllers.length === 0) {
            setSelectedController("");
            return;
        }
        if (!availableControllers.includes(selectedController)) {
            setSelectedController(availableControllers[0]);
        }
    }, [availableControllers, selectedController]);

    const handleAdd = () => {
        onAddController(object.uuid, selectedController)
    };

    return (
        <div className="controller-map-editor">
            {entries.length === 0 ? (
                <div className="panel-empty">Sin controllers</div>
            ) : (
                entries.map(([controllerName, controllerObj]) => (
                    <ControllerEntry
                        key={`${path.join(".")}.${controllerName}`}
                        controllerName={controllerName}
                        controllerObj={controllerObj}
                        path={path}
                        editorData={editorData}
                        onCommit={onCommit}
                        onAddController={onAddController}
                        onDeleteController={onDeleteController}
                        gameControllers={gameControllers}
                        controllersByType={controllersByType}
                        templatesByType={templatesByType}
                    />
                ))
            )}

            <div className="controller-add-bar">
                {availableControllers.length > 0 ? (
                    <>
                        <select
                            className="controller-add-select"
                            value={selectedController}
                            onChange={(e) => setSelectedController(e.target.value)}
                            aria-label="Seleccionar controller a agregar"
                        >
                            {availableControllers.map((name) => (
                                <option key={name} value={name}>
                                    {name}
                                </option>
                            ))}
                        </select>
                        <button
                            type="button"
                            className="controller-add-btn"
                            onClick={handleAdd}
                        >
                            + Agregar
                        </button>
                    </>
                ) : (
                    <span className="controller-add-empty">
                        No hay más controllers disponibles para agregar
                    </span>
                )}
            </div>
        </div>
    );
}

function normalizeBoolean(raw) {
    if (typeof raw === "boolean") return raw;
    if (typeof raw === "number") return raw !== 0;
    if (typeof raw === "string") {
        const lower = raw.trim().toLowerCase();
        if (lower === "true" || lower === "1") return true;
        if (lower === "false" || lower === "0" || lower === "") return false;
    }
    return Boolean(raw);
}

function BooleanEditor({ object, attName, value, onCommit }) {
    const checked = normalizeBoolean(value);

    const handleChange = (e) => {
        const nextChecked = e.target.checked;
        if (nextChecked !== checked) {
            onCommit?.(object, attName, nextChecked);
        }
    };

    return (
        <label className="bool-editor">
            <input
                type="checkbox"
                className="bool-checkbox"
                checked={checked}
                onChange={handleChange}
            />
            <span className="bool-state-label">{checked ? "True" : "False"}</span>
        </label>
    );
}

function normalizeFloat(raw) {
    const num = typeof raw === "number" ? raw : Number(raw);
    return Number.isFinite(num) ? num : 0;
}

function formatFloatString(num) {
    return Number.isFinite(num) ? String(Number(num.toFixed(4))) : "0";
}

function FloatEditor({ object, attName, value, onCommit }) {
    const baseNum = normalizeFloat(value);
    const [draft, setDraft] = useState(() => formatFloatString(baseNum));
    const isFocusedRef = useRef(false);
    const draftRef = useRef(draft);
    draftRef.current = draft;

    useEffect(() => {
        if (isFocusedRef.current) return;
        setDraft(formatFloatString(baseNum));
    }, [baseNum]);

    const handleFocus = () => {
        isFocusedRef.current = true;
    };

    const handleChange = (nextText) => {
        const sanitized = nextText.replace(",", ".");
        if (sanitized === "" || PARTIAL_FLOAT_REGEX.test(sanitized)) {
            setDraft(sanitized);
        }
    };

    const commitValue = () => {
        const rawStr = (draftRef.current ?? "").trim();
        const parsed = parseFloat(rawStr);
        const finalNum = Number.isFinite(parsed) ? parsed : baseNum;

        const formatted = formatFloatString(finalNum);
        setDraft(formatted);

        if (finalNum !== baseNum) {
            onCommit?.(object, attName, finalNum);
        }
    };

    const handleBlur = () => {
        isFocusedRef.current = false;
        commitValue();
    };

    const handleKeyDown = (e) => {
        if (e.key === "Enter") {
            e.preventDefault();
            commitValue();
            e.currentTarget.blur();
        } else if (e.key === "Escape") {
            e.preventDefault();
            isFocusedRef.current = false;
            setDraft(formatFloatString(baseNum));
            e.currentTarget.blur();
        }
    };

    return (
        <input
            type="text"
            inputMode="decimal"
            className="attr-input float-input"
            value={draft}
            onFocus={handleFocus}
            onChange={(e) => handleChange(e.target.value)}
            onBlur={handleBlur}
            onKeyDown={handleKeyDown}
            spellCheck={false}
            autoComplete="off"
        />
    );
}

function normalizeEnumOptions(rawValues) {
    if (Array.isArray(rawValues)) {
        return rawValues.map((entry, idx) => {
            if (entry && typeof entry === "object") {
                const label =
                    entry.label ?? entry.name ?? entry.key ?? entry.text ?? String(entry.value ?? idx);
                const optionValue =
                    entry.value !== undefined ? entry.value : (entry.name ?? entry.key ?? label);
                return {
                    id: `${String(optionValue)}#${idx}`,
                    label: String(label),
                    value: optionValue,
                };
            }
            return {
                id: `${String(entry)}#${idx}`,
                label: String(entry),
                value: entry,
            };
        });
    }

    if (rawValues && typeof rawValues === "object") {
        return Object.entries(rawValues).map(([label, optionValue], idx) => ({
            id: `${String(optionValue)}#${idx}`,
            label: String(label),
            value: optionValue,
        }));
    }

    return [];
}

function resolveSelectedOptionIndex(options, currentValue) {
    if (options.length === 0 || currentValue === undefined || currentValue === null) {
        return -1;
    }

    // 1. Coincidencia exacta por value
    let foundIdx = options.findIndex((opt) => opt.value === currentValue);
    if (foundIdx !== -1) return foundIdx;

    // 2. Coincidencia por representación en string (útil si C++ manda int y el option es string o viceversa)
    foundIdx = options.findIndex((opt) => String(opt.value) === String(currentValue));
    if (foundIdx !== -1) return foundIdx;

    // 3. Coincidencia por label/name del enum
    foundIdx = options.findIndex((opt) => opt.label === String(currentValue));
    return foundIdx;
}

function EnumEditor({ object, attName, value, attrMeta, onCommit }) {
    const options = normalizeEnumOptions(attrMeta?.values);
    const selectedIdx = resolveSelectedOptionIndex(options, value);

    const handleChange = (e) => {
        const nextIdx = Number(e.target.value);
        const chosen = options[nextIdx];
        if (!chosen) return;

        if (chosen.value !== value) {
            onCommit?.(object, attName, chosen.value);
        }
    };

    if (options.length === 0) {
        return <span className="attr-val-muted">{String(value ?? "Sin opciones")}</span>;
    }

    return (
        <select
            className="attr-select"
            value={selectedIdx >= 0 ? String(selectedIdx) : ""}
            onChange={handleChange}
        >
            {selectedIdx < 0 && (
                <option value="" disabled>
                    {String(value)}
                </option>
            )}
            {options.map((opt, idx) => (
                <option key={opt.id} value={String(idx)}>
                    {opt.label}
                </option>
            ))}
        </select>
    );
}

//jedv_t_projection
function sanitizeSection(rawSection, defaults) {
    const src = rawSection && typeof rawSection === "object" ? rawSection : {};
    const result = {};

    for (const key of Object.keys(defaults)) {
        const candidate = src[key] !== undefined ? Number(src[key]) : defaults[key];
        result[key] = Number.isFinite(candidate) ? candidate : defaults[key];
    }

    return result;
}

function normalizeProjectionData(raw) {
    const src = raw && typeof raw === "object" ? raw : {};
    const projectionType =
        src.projectionType === "orthographic"
            ? "orthographic"
            : "perspective";

    return {
        projectionType,
        perspective: sanitizeSection(src.perspective, DEFAULT_PERSPECTIVE),
        orthographic: sanitizeSection(src.orthographic, DEFAULT_ORTHOGRAPHIC),
    };
}

function ScalarNumberField({ label, value, onCommitNumber }) {
    const [draft, setDraft] = useState(() => formatFloatString(value));
    const isFocusedRef = useRef(false);
    const draftRef = useRef(draft);
    draftRef.current = draft;

    useEffect(() => {
        if (isFocusedRef.current) return;
        setDraft(formatFloatString(value));
    }, [value]);

    const handleChange = (nextText) => {
        const sanitized = nextText.replace(",", ".");
        if (sanitized === "" || PARTIAL_FLOAT_REGEX.test(sanitized)) {
            setDraft(sanitized);
        }
    };

    const commit = () => {
        const rawStr = (draftRef.current ?? "").trim();
        const parsed = parseFloat(rawStr);
        const finalNum = Number.isFinite(parsed) ? parsed : value;
        setDraft(formatFloatString(finalNum));

        if (finalNum !== value) {
            onCommitNumber?.(finalNum);
        }
    };

    const handleBlur = () => {
        isFocusedRef.current = false;
        commit();
    };

    const handleKeyDown = (e) => {
        if (e.key === "Enter") {
            e.preventDefault();
            commit();
            e.currentTarget.blur();
        } else if (e.key === "Escape") {
            e.preventDefault();
            isFocusedRef.current = false;
            setDraft(formatFloatString(value));
            e.currentTarget.blur();
        }
    };

    return (
        <div className="projection-field-row">
            <span className="projection-field-label">{label}</span>
            <input
                type="text"
                inputMode="decimal"
                className="attr-input float-input projection-field-input"
                value={draft}
                onFocus={() => {
                    isFocusedRef.current = true;
                }}
                onChange={(e) => handleChange(e.target.value)}
                onBlur={handleBlur}
                onKeyDown={handleKeyDown}
                spellCheck={false}
                autoComplete="off"
            />
        </div>
    );
}

function ProjectionTypeEditor({ object, attName, value, onCommit }) {
    const data = normalizeProjectionData(value);
    const isOrtho = data.projectionType === "orthographic";
    const activeSection = isOrtho ? data.orthographic : data.perspective;
    const activeFields = isOrtho ? ORTHOGRAPHIC_FIELDS : PERSPECTIVE_FIELDS;

    const emitFullObject = (nextType, nextPerspective, nextOrthographic) => {
        onCommit?.(object, attName, {
            projectionType: nextType,
            perspective: { ...nextPerspective },
            orthographic: { ...nextOrthographic },
        });
    };

    const handleTypeChange = (e) => {
        const nextType = e.target.value === "orthographic" ? "orthographic" : "perspective";
        if (nextType !== data.projectionType) {
            emitFullObject(nextType, data.perspective, data.orthographic);
        }
    };

    const handleFieldCommit = (fieldKey, nextNum) => {
        if (isOrtho) {
            const nextOrtho = {
                ...data.orthographic,
                [fieldKey]: nextNum,
            };
            emitFullObject(data.projectionType, data.perspective, nextOrtho);
        } else {
            const nextPersp = {
                ...data.perspective,
                [fieldKey]: nextNum,
            };
            emitFullObject(data.projectionType, nextPersp, data.orthographic);
        }
    };

    return (
        <div className="projection-editor">
            <select
                className="attr-select"
                value={data.projectionType}
                onChange={handleTypeChange}
            >
                <option value="perspective">perspective</option>
                <option value="orthographic">orthographic</option>
            </select>

            <div className="projection-params-box">
                <div className="projection-params-title">{data.projectionType}</div>
                {activeFields.map((field) => (
                    <ScalarNumberField
                        key={`${data.projectionType}.${field.key}`}
                        label={field.label}
                        value={activeSection[field.key]}
                        onCommitNumber={(nextNum) => handleFieldCommit(field.key, nextNum)}
                    />
                ))}
            </div>
        </div>
    );
}

function normalizeVec3Array(raw, fallback = [0, 0, 0]) {
    if (Array.isArray(raw)) {
        return [
            Number.isFinite(Number(raw[0])) ? Number(raw[0]) : fallback[0],
            Number.isFinite(Number(raw[1])) ? Number(raw[1]) : fallback[1],
            Number.isFinite(Number(raw[2])) ? Number(raw[2]) : fallback[2],
        ];
    }
    if (raw && typeof raw === "object") {
        return [
            Number.isFinite(Number(raw.x)) ? Number(raw.x) : fallback[0],
            Number.isFinite(Number(raw.y)) ? Number(raw.y) : fallback[1],
            Number.isFinite(Number(raw.z)) ? Number(raw.z) : fallback[2],
        ];
    }
    return [...fallback];
}

function normalizeFiniteNumber(raw, fallback) {
    const n = typeof raw === "number" ? raw : Number(raw);
    return Number.isFinite(n) ? n : fallback;
}

function normalizeLightData(raw) {
    const src = raw && typeof raw === "object" ? raw : {};
    const candidateType = src.lightType ?? src.type;
    const lightType = LIGHT_TYPES.includes(candidateType)
        ? candidateType
        : DEFAULT_LIGHT_DATA.lightType;

    const rawBrightness = src.brightness ?? src.intensity;

    return {
        lightType,
        color: normalizeVec3Array(src.color, DEFAULT_LIGHT_DATA.color),
        brightness: normalizeFiniteNumber(rawBrightness, DEFAULT_LIGHT_DATA.brightness),
        position: normalizeVec3Array(src.position, DEFAULT_LIGHT_DATA.position),
        rotation: normalizeVec3Array(src.rotation, DEFAULT_LIGHT_DATA.rotation),
        attenuation: normalizeVec3Array(src.attenuation, DEFAULT_LIGHT_DATA.attenuation),
        coneAngle: normalizeFiniteNumber(src.coneAngle, DEFAULT_LIGHT_DATA.coneAngle),
        hasShadowMaps: normalizeBoolean(src.hasShadowMaps),
        shadowMapSize: normalizeFiniteNumber(src.shadowMapSize, DEFAULT_LIGHT_DATA.shadowMapSize),
        nearZ: normalizeFiniteNumber(src.nearZ, DEFAULT_LIGHT_DATA.nearZ),
        farZ: normalizeFiniteNumber(src.farZ, DEFAULT_LIGHT_DATA.farZ),
        zBias: normalizeFiniteNumber(src.zBias, DEFAULT_LIGHT_DATA.zBias),
    };
}

const clamp01 = (v) => Math.min(1, Math.max(0, Number.isFinite(v) ? v : 0));

function float01ToHex([r, g, b]) {
    const toByte = (v) =>
        Math.round(clamp01(v) * 255)
            .toString(16)
            .padStart(2, "0");
    return `#${toByte(r)}${toByte(g)}${toByte(b)}`;
}

function hexToFloat01(hex) {
    const clean = hex.replace("#", "");
    if (clean.length !== 6) return [1, 1, 1];
    const r = parseInt(clean.slice(0, 2), 16) / 255;
    const g = parseInt(clean.slice(2, 4), 16) / 255;
    const b = parseInt(clean.slice(4, 6), 16) / 255;
    return [r, g, b];
}

function LightTypeEditor({ object, attName, onCommit }) {
    const data = normalizeLightData(object);
    const { lightType, hasShadowMaps } = data;

    const isAmbient = lightType === "Ambient";
    const hasAttenuation = lightType === "Spot" || lightType === "Point";
    const hasConeAngle = lightType === "Spot";
    const supportsShadows = !isAmbient;
    const showShadowDetails = supportsShadows && hasShadowMaps;

    const emitFullLightObject = (nextPatch) => {
        for (const [key, value] of Object.entries(nextPatch)) {
            console.log(key,value)
            onCommit?.(object, key, value)
        }
    };

    const handleTypeChange = (e) => {
        const nextType = e.target.value;
        if (LIGHT_TYPES.includes(nextType) && nextType !== lightType) {
            emitFullLightObject({ lightType: nextType });
        }
    };

    return (
        <div className="light-editor">
            <select
                className="attr-select"
                value={lightType}
                onChange={handleTypeChange}
            >
                {LIGHT_TYPES.map((typeName) => (
                    <option key={typeName} value={typeName}>
                        {typeName}
                    </option>
                ))}
            </select>

            <div className="light-params-box">
                <div className="projection-field-row">
                    <span className="projection-field-label">color</span>
                    <div className="light-field-control" style={{ display: "flex", gap: "6px", alignItems: "center" }}>
                        <input
                            type="color"
                            value={float01ToHex(data.color)}
                            onChange={(e) =>
                                emitFullLightObject({ color: hexToFloat01(e.target.value) })
                            }
                        />
                        <Float3Editor
                            value={data.color}
                            onCommit={(_,__, nextColor) =>
                                emitFullLightObject({ color: normalizeVec3Array(nextColor, data.color) })
                            }
                        />
                    </div>
                </div>

                <div className="projection-field-row">
                    <span className="projection-field-label">brightness</span>
                    <div className="light-field-control">
                        <FloatEditor
                            value={data.brightness}
                            onCommit={(_,__,nextBrightness) =>
                                emitFullLightObject({ brightness: nextBrightness })
                            }
                        />
                    </div>
                </div>

                {hasAttenuation && (
                    <div className="projection-field-row">
                        <span className="projection-field-label">attenuation</span>
                        <div className="light-field-control">
                            <Float3Editor
                                value={data.attenuation}
                                onCommit={(_,__, nextAtt) =>
                                    emitFullLightObject({ attenuation: normalizeVec3Array(nextAtt, data.attenuation) })
                                }
                            />
                        </div>
                    </div>
                )}

                {hasConeAngle && (
                    <div className="projection-field-row">
                        <span className="projection-field-label">coneAngle</span>
                        <div className="light-field-control">
                            <FloatEditor
                                value={data.coneAngle}
                                onCommit={(_,__, nextConeAngle) =>
                                    emitFullLightObject({ coneAngle: nextConeAngle })
                                }
                            />
                        </div>
                    </div>
                )}

                {supportsShadows && (
                    <>
                        <div className="projection-field-row">
                            <span className="projection-field-label">hasShadowMaps</span>
                            <div className="light-field-control">
                                <BooleanEditor
                                    value={hasShadowMaps}
                                    onCommit={(_,__, nextHasShadows) =>
                                        emitFullLightObject({ hasShadowMaps: nextHasShadows })
                                    }
                                />
                            </div>
                        </div>

                        {showShadowDetails && (
                            <div className="light-shadow-box">
                                <div className="projection-field-row">
                                    <span className="projection-field-label">shadowMapSize</span>
                                    <div className="light-field-control">
                                        <FloatEditor
                                            value={data.shadowMapSize}
                                            onCommit={(_,__, nextSize) =>
                                                emitFullLightObject({ shadowMapSize: nextSize })
                                            }
                                        />
                                    </div>
                                </div>

                                <div className="projection-field-row">
                                    <span className="projection-field-label">nearZ</span>
                                    <div className="light-field-control">
                                        <FloatEditor
                                            value={data.nearZ}
                                            onCommit={(_,__, nextNearZ) =>
                                                emitFullLightObject({ nearZ: nextNearZ })
                                            }
                                        />
                                    </div>
                                </div>

                                <div className="projection-field-row">
                                    <span className="projection-field-label">farZ</span>
                                    <div className="light-field-control">
                                        <FloatEditor
                                            value={data.farZ}
                                            onCommit={(_,__, nextFarZ) =>
                                                emitFullLightObject({ farZ: nextFarZ })
                                            }
                                        />
                                    </div>
                                </div>

                                <div className="projection-field-row">
                                    <span className="projection-field-label">zBias</span>
                                    <div className="light-field-control">
                                        <FloatEditor
                                            value={data.zBias}
                                            onCommit={(_,__, nextZBias) =>
                                                emitFullLightObject({ zBias: nextZBias })
                                            }
                                        />
                                    </div>
                                </div>
                            </div>
                        )}
                    </>
                )}
            </div>
        </div>
    );
}

function ResourceVector({ type, object, attName, value, onCommit, resourcesByType }) {
    const resources = useMemo(
        () => resourcesByType.get(type) ?? [],
        [type, resourcesByType]
    );

    const safeValue = Array.isArray(value) ? value : [];

    const selectedResources = useMemo(
        () =>
            safeValue.map((uuid) => {
                const found = resources.find((controller) => controller.uuid === uuid);
                return { uuid, name: found?.name ?? uuid };
            }),
        [safeValue, resources]
    );

    const nonSelectedResources = useMemo(
        () => resources.filter(({ uuid }) => !safeValue.includes(uuid)),
        [safeValue, resources]
    );

    const handleChange = (index, newUuid) => {
        if (!newUuid) return;

        if (index < safeValue.length) {
            const nextValue = safeValue.map((item, idx) => (idx === index ? newUuid : item));
            onCommit?.(object, attName, nextValue);
        } else {
            const nextValue = [...safeValue, newUuid];
            onCommit?.(object, attName, nextValue);
        }
    };

    return (
        <div className="resources-vector">
            {selectedResources.map((selected, index) => {
                const options = [selected, ...nonSelectedResources];
                return (
                    <select
                        key={`${selected.uuid}-${index}`}
                        className="attr-select"
                        value={selected.uuid}
                        onChange={(e) => handleChange(index, e.target.value)}
                    >
                        {options.map((opt) => (
                            <option key={opt.uuid} value={opt.uuid}>
                                {opt.name}
                            </option>
                        ))}
                    </select>
                );
            })}

            {nonSelectedResources.length > 0 &&
            <select
                key={`add-${safeValue.length}`}
                className="attr-select"
                value=""
                onChange={(e) => {
                    const chosenUuid = e.target.value;
                    e.target.value = "";
                    handleChange(safeValue.length, chosenUuid);
                }}
            >
                <option value="" disabled>
                    + Seleccionar {type}...
                </option>
                {nonSelectedResources.map((opt) => (
                    <option key={opt.uuid} value={opt.uuid}>
                        {opt.name}
                    </option>
                ))}
            </select>
            }
        </div>
    );
}

function ResourceSingle({ type, object, attName, value, onCommit, resourcesByType }) {
    const resources = useMemo(
        () => resourcesByType.get(type) ?? [],
        [type, resourcesByType]
    );

    const currentUuid = typeof value === "string" ? value : "";

    const options = useMemo(() => {
        if (!currentUuid) return resources;
        const alreadyInList = resources.some((res) => res.uuid === currentUuid);
        if (alreadyInList) return resources;
        return [{ uuid: currentUuid, name: currentUuid }, ...resources];
    }, [resources, currentUuid]);

    const handleChange = (e) => {
        const nextUuid = e.target.value;
        onCommit?.(object, attName, nextUuid);
    };

    return (
        <div className="resource-single">
            <select
                className="attr-select"
                value={currentUuid}
                onChange={handleChange}
            >
                <option value="">
                    -- Sin {type} --
                </option>
                {options.map((opt) => (
                    <option key={opt.uuid} value={opt.uuid}>
                        {opt.name}
                    </option>
                ))}
            </select>
        </div>
    );
}

function extractMeshUuid(rawMesh) {
    if (typeof rawMesh === "string") return rawMesh;
    if (rawMesh && typeof rawMesh === "object") {
        if (typeof rawMesh.primitive === "string") return rawMesh.primitive;
        if (typeof rawMesh.uuid === "string") return rawMesh.uuid;
    }
    return "";
}

function MeshMaterial({ object, attName, value, onCommit, resourcesByType }) {
    const meshes = useMemo(
        () => resourcesByType?.get("Meshes") ?? [],
        [resourcesByType]
    );

    const materials = useMemo(
        () => resourcesByType?.get("Materials") ?? [],
        [resourcesByType]
    );

    const src = value && typeof value === "object" ? value : {};
    const rawMesh = src.mesh ?? src.Mesh;
    const meshUuid = extractMeshUuid(rawMesh);
    const materialUuid =
        typeof (src.material ?? src.Material) === "string" ? (src.material ?? src.Material) : "";

    const meshOptions = useMemo(() => {
        if (!meshUuid) return meshes;
        if (meshes.some((item) => item.uuid === meshUuid)) return meshes;
        return [{ uuid: meshUuid, name: meshUuid }, ...meshes];
    }, [meshes, meshUuid]);

    const materialOptions = useMemo(() => {
        if (!materialUuid) return materials;
        if (materials.some((item) => item.uuid === materialUuid)) return materials;
        return [{ uuid: materialUuid, name: materialUuid }, ...materials];
    }, [materials, materialUuid]);

    const emitChange = (nextMeshUuid, nextMaterialUuid) => {
        const baseMeshObj = rawMesh && typeof rawMesh === "object" ? rawMesh : {};
        const nextMesh = nextMeshUuid
            ? { ...baseMeshObj, primitive: nextMeshUuid }
            : { ...baseMeshObj, primitive: "" };

        onCommit?.(object, attName, {
            ...src,
            mesh: nextMesh,
            material: nextMaterialUuid,
        });
    };

    return (
        <div className="mesh-material-editor">
            <div className="projection-field-row">
                <span className="projection-field-label">Mesh</span>
                <div className="light-field-control">
                    <select
                        className="attr-select"
                        value={meshUuid}
                        onChange={(e) => emitChange(e.target.value, materialUuid)}
                    >
                        <option value="">-- Sin Mesh --</option>
                        {meshOptions.map((opt) => (
                            <option key={opt.uuid} value={opt.uuid}>
                                {opt.name}
                            </option>
                        ))}
                    </select>
                </div>
            </div>

            <div className="projection-field-row">
                <span className="projection-field-label">Material</span>
                <div className="light-field-control">
                    <select
                        className="attr-select"
                        value={materialUuid}
                        onChange={(e) => emitChange(meshUuid, e.target.value)}
                    >
                        <option value="">-- Sin Material --</option>
                        {materialOptions.map((opt) => (
                            <option key={opt.uuid} value={opt.uuid}>
                                {opt.name}
                            </option>
                        ))}
                    </select>
                </div>
            </div>
        </div>
    );
}

export const attributesMap = new Map([
    [
        "jedv_t_so_name",
        ({ object, attName, value, onCommit }) => <SoNameEditor object={object} attName={attName} value={value} onCommit={onCommit} />,
    ],
    [
        "jedv_t_float3",
        ({ object, attName, value, onCommit }) => <Float3Editor object={object} attName={attName} value={value} onCommit={onCommit} />,
    ],
    [
        "jedv_t_float3_angle",
        ({ object, attName, value, onCommit }) => <Float3AngleEditor object={object} attName={attName} value={value} onCommit={onCommit} />,
    ],
    [
        "jedv_t_controller_map",
       ({ object, attName, value, path, editorData, onCommit, onAddController, onDeleteController, gameControllers, controllersByType, templatesByType }) => (
            <ControllerMapEditor
                object={object}
                attName={attName}
                value={value}
                path={path}
                editorData={editorData}
                onCommit={onCommit}
                onAddController={onAddController}
                onDeleteController={onDeleteController}
                gameControllers={gameControllers}
                controllersByType={controllersByType}
                templatesByType={templatesByType}
            />
        ),
    ],
    [
        "jedv_t_boolean",
        ({ object, attName, value, onCommit }) => <BooleanEditor object={object} attName={attName} value={value} onCommit={onCommit} />,
    ]
    ,
    [
        "jedv_t_float",
        ({ object, attName, value, onCommit }) => <FloatEditor object={object} attName={attName} value={value} onCommit={onCommit} />,
    ],
    [
        "jedv_t_enum",
        ({ object, attName, value, attrMeta, onCommit }) =>  <EnumEditor object={object} attName={attName} value={value} attrMeta={attrMeta} onCommit={onCommit} />,
    ],
    [
        "jedv_t_projection_type",
        ({ object, attName, value, onCommit }) => <ProjectionTypeEditor object={object} attName={attName} value={value} onCommit={onCommit} />,
    ],
    [
        "jedv_t_lighttype",
        ({ object, attName, value, onCommit, controllersByType }) => <LightTypeEditor object={object} attName={attName} value={value} onCommit={onCommit} controllersByType={controllersByType} />,
    ],
    [
        "jedv_t_so_camera_vector",
        ({ object, attName, value, onCommit, controllersByType }) => <ResourceVector type="camera" object={object} attName={attName} value={value} onCommit={onCommit} resourcesByType={controllersByType} />,
    ],
    [
        "jedv_t_te_renderpass_vector",
        ({ object, attName, value, onCommit, templatesByType }) =>  <ResourceVector type="RenderPasses" object={object} attName={attName} value={value} onCommit={onCommit} resourcesByType={templatesByType} />,
    ],
    [
        "jedv_t_te_sound",
        ({ object, attName, value, onCommit, templatesByType }) =>  <ResourceVector type="Sounds" object={object} attName={attName} value={value} onCommit={onCommit} resourcesByType={templatesByType} />,
    ],
    [
        "jedv_t_te_model3d",
        ({ object, attName, value, onCommit, templatesByType }) => <ResourceSingle type="Model3Ds" object={object} attName={attName} value={value} onCommit={onCommit} resourcesByType={templatesByType} />,
    ],
    [
        "jedv_t_so_renderable",
        ({ object, attName, value, onCommit, controllersByType }) => <ResourceSingle type="renderable" object={object} attName={attName} value={value} onCommit={onCommit} resourcesByType={controllersByType} />,
    ],
    [
        "jedv_t_mesh_material",
        ({ object, attName, value, onCommit, templatesByType }) => <MeshMaterial object={object} attName={attName} value={value} onCommit={onCommit} resourcesByType={templatesByType} />,
    ],
    [
        "jedv_t_animation_sequence",
        ({ object, attName, value, attrMeta, onCommit }) =>  <EnumEditor object={object} attName={attName} value={value} attrMeta={attrMeta} onCommit={onCommit} />,
    ],
]);