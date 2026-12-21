"use client";

import { useState } from "react";
import type { Variable, VariableValue } from "@loupi/shared";
import { fetchVariableAction, saveVariablesAction } from "./actions";

function nextId(): string {
  return crypto.randomUUID().replaceAll("-", "").slice(0, 12);
}

export function VariablesForm({ siteId, initial }: { siteId: string; initial: Variable[] }) {
  const [variables, setVariables] = useState(initial);
  const [status, setStatus] = useState("");
  const [pending, setPending] = useState(false);

  function update(id: string, patch: Partial<Variable>) {
    setVariables((current) => current.map((item) => (item.id === id ? { ...item, ...patch } : item)));
  }

  function updateValue(id: string, code: string, text: string) {
    setVariables((current) =>
      current.map((item) =>
        item.id === id ? { ...item, values: item.values.map((value) => (value.code === code ? { ...value, text } : value)) } : item,
      ),
    );
  }

  async function fetchOne(item: Variable) {
    setPending(true);
    setStatus("");
    const result = await fetchVariableAction(siteId, item.sourceEnv, item.sourcePath);
    setPending(false);
    if (!result.ok) {
      setStatus(result.message);
      return;
    }
    update(item.id, { values: result.values });
    setStatus(`Fetched ${result.values.length} places. Save to keep them.`);
  }

  async function save() {
    setPending(true);
    setStatus("");
    const result = await saveVariablesAction(siteId, { variables });
    setPending(false);
    setStatus(result.ok ? "Saved." : result.message);
  }

  return (
    <div className="loom-projects">
      {variables.length === 0 ? <p>No variables yet. Add one, then drop a Variable block on a page and type its key.</p> : null}
      {variables.map((item) => (
        <section key={item.id} className="loom-project">
          <div className="loom-inline-form">
            <label>
              Name
              <input className="loom-field" value={item.label} onChange={(event) => update(item.id, { label: event.target.value })} />
            </label>
            <label>
              Key
              <input className="loom-field" value={item.key} spellCheck={false} onChange={(event) => update(item.id, { key: event.target.value.trim().toLowerCase() })} />
            </label>
          </div>
          <div className="loom-inline-form">
            <label>
              Source variable
              <input
                className="loom-field"
                value={item.sourceEnv}
                placeholder="LOOM_DATA_URL"
                spellCheck={false}
                onChange={(event) => update(item.id, { sourceEnv: event.target.value.trim() })}
              />
            </label>
            <label>
              JSON path
              <input
                className="loom-field"
                value={item.sourcePath}
                placeholder="members_by_country"
                spellCheck={false}
                onChange={(event) => update(item.id, { sourcePath: event.target.value })}
              />
            </label>
            <button className="loom-ghost" type="button" disabled={pending || item.sourceEnv === ""} onClick={() => void fetchOne(item)}>
              Fetch
            </button>
          </div>
          <div className="loom-milestones">
            <h3>Places</h3>
            {item.values.map((value) => (
              <div key={value.code} className="loom-milestone">
                <input className="loom-field" value={value.code} aria-label="Jurisdiction" readOnly />
                <input className="loom-field" value={value.text} aria-label="Value" onChange={(event) => updateValue(item.id, value.code, event.target.value)} />
                <button
                  className="loom-ghost"
                  type="button"
                  onClick={() => update(item.id, { values: item.values.filter((entry) => entry.code !== value.code) })}
                >
                  Remove
                </button>
              </div>
            ))}
            <AddPlace
              onAdd={(value: VariableValue) => {
                if (item.values.some((entry) => entry.code === value.code)) {
                  setStatus(`${value.code} is already on this variable.`);
                  return;
                }
                update(item.id, { values: [...item.values, value] });
              }}
            />
          </div>
          <button className="loom-ghost" type="button" onClick={() => setVariables((current) => current.filter((entry) => entry.id !== item.id))}>
            Remove variable
          </button>
        </section>
      ))}
      <div className="loom-project-actions">
        <button
          className="loom-ghost"
          type="button"
          onClick={() =>
            setVariables((current) => [
              ...current,
              { id: nextId(), key: "place", label: "Place", sourceEnv: "", sourcePath: "", values: [] },
            ])
          }
        >
          Add variable
        </button>
        <button className="loom-primary" type="button" disabled={pending} onClick={() => void save()}>
          {pending ? "Saving…" : "Save"}
        </button>
        {status ? <p className={status === "Saved." ? "loom-form-note" : "loom-form-error"}>{status}</p> : null}
      </div>
    </div>
  );
}

function AddPlace({ onAdd }: { onAdd: (value: VariableValue) => void }) {
  const [code, setCode] = useState("");
  const [text, setText] = useState("");
  return (
    <div className="loom-milestone">
      <input className="loom-field" value={code} aria-label="New jurisdiction" placeholder="it" maxLength={2} onChange={(event) => setCode(event.target.value.toLowerCase())} />
      <input className="loom-field" value={text} aria-label="New value" placeholder="Value" onChange={(event) => setText(event.target.value)} />
      <button
        className="loom-ghost"
        type="button"
        onClick={() => {
          if (!/^[a-z]{2}$/.test(code)) return;
          onAdd({ code, text });
          setCode("");
          setText("");
        }}
      >
        Add place
      </button>
    </div>
  );
}
