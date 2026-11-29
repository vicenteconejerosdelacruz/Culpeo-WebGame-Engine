// src/main.jsx
import { StrictMode } from "react";
import { createRoot } from "react-dom/client";
import { EngineBridge } from "./bridge/engineBridge";
import App from "./App";
import "./styles/editor.css";

EngineBridge.init();

const appTree = import.meta.env.DEV ? (
    <App />
) : (
    <StrictMode>
        <App />
    </StrictMode>
);

createRoot(document.getElementById("root")).render(appTree);