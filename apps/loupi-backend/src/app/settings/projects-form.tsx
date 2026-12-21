"use client";

import { useState } from "react";
import type { Project } from "../../projects";
import { saveProjectsAction } from "./actions";

function nextId(): string {
  return crypto.randomUUID().replaceAll("-", "").slice(0, 12);
}

export function ProjectsForm({ siteId, initial }: { siteId: string; initial: Project[] }) {
  const [projects, setProjects] = useState(initial);
  const [status, setStatus] = useState("");
  const [pending, setPending] = useState(false);

  function updateProject(id: string, patch: Partial<Project>) {
    setProjects((current) => current.map((project) => (project.id === id ? { ...project, ...patch } : project)));
  }

  async function save() {
    setPending(true);
    setStatus("");
    const result = await saveProjectsAction(siteId, { projects });
    setPending(false);
    setStatus(result.ok ? "Saved." : result.message);
  }

  return (
    <div className="loom-projects">
      {projects.length === 0 ? <p>No projects yet.</p> : null}
      {projects.map((project) => (
        <section key={project.id} className="loom-project">
          <label>
            Project
            <input className="loom-field" value={project.name} onChange={(event) => updateProject(project.id, { name: event.target.value })} />
          </label>
          <label>
            Summary
            <textarea className="loom-field" value={project.summary} onChange={(event) => updateProject(project.id, { summary: event.target.value })} />
          </label>
          <div className="loom-milestones">
            <h3>Milestones</h3>
            {project.milestones.map((milestone) => (
              <div key={milestone.id} className="loom-milestone">
                <input
                  className="loom-field"
                  value={milestone.name}
                  aria-label="Milestone"
                  onChange={(event) =>
                    updateProject(project.id, {
                      milestones: project.milestones.map((item) => (item.id === milestone.id ? { ...item, name: event.target.value } : item)),
                    })
                  }
                />
                <input
                  className="loom-field"
                  value={milestone.note}
                  aria-label="Milestone note"
                  placeholder="Note"
                  onChange={(event) =>
                    updateProject(project.id, {
                      milestones: project.milestones.map((item) => (item.id === milestone.id ? { ...item, note: event.target.value } : item)),
                    })
                  }
                />
                <button
                  className="loom-ghost"
                  type="button"
                  onClick={() =>
                    updateProject(project.id, {
                      milestones: project.milestones.filter((item) => item.id !== milestone.id),
                    })
                  }
                >
                  Remove
                </button>
              </div>
            ))}
            <button
              className="loom-ghost"
              type="button"
              onClick={() =>
                updateProject(project.id, {
                  milestones: [...project.milestones, { id: nextId(), name: "Milestone", note: "" }],
                })
              }
            >
              Add milestone
            </button>
          </div>
          <button className="loom-ghost" type="button" onClick={() => setProjects((current) => current.filter((item) => item.id !== project.id))}>
            Remove project
          </button>
        </section>
      ))}
      <div className="loom-project-actions">
        <button
          className="loom-ghost"
          type="button"
          onClick={() => setProjects((current) => [...current, { id: nextId(), name: "New project", summary: "", milestones: [] }])}
        >
          Add project
        </button>
        <button className="loom-primary" type="button" disabled={pending} onClick={() => void save()}>
          {pending ? "Saving…" : "Save"}
        </button>
        {status ? <p className={status === "Saved." ? "loom-form-note" : "loom-form-error"}>{status}</p> : null}
      </div>
    </div>
  );
}
