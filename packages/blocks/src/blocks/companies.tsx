import type { CSSProperties } from "react";
import { LoupiMark } from "../mark";
import { Hint } from "../hint";
import type { BlockDefinition } from "../types";
import { asRecords, recordString, safeColor } from "../value";

const projectFields = {
  name: { type: "text" as const, label: "Project" },
  text: { type: "textarea" as const, label: "Text" },
  color: { type: "color" as const, label: "Color" },
  logo: { type: "color" as const, label: "Logo color" },
};

function chosen(value: string, fallback: string): string {
  return safeColor(value) ?? fallback;
}

export const companies: BlockDefinition = {
  type: "companies",
  label: "Companies",
  category: "Content",
  fields: {
    companies: {
      type: "array",
      label: "Companies",
      max: 12,
      summaryKey: "name",
      defaultItemProps: {
        name: "Company",
        text: "",
        color: "#d75a33",
        logo: "",
        projects: [],
      },
      arrayFields: {
        name: { type: "text", label: "Company" },
        text: { type: "textarea", label: "Text" },
        color: { type: "color", label: "Color" },
        logo: { type: "color", label: "Logo color" },
        projects: {
          type: "array",
          label: "Projects",
          max: 12,
          summaryKey: "name",
          defaultItemProps: { name: "Project", text: "", color: "", logo: "" },
          arrayFields: projectFields,
        },
      },
    },
  },
  defaultProps: { companies: [] },
  render(props, _slots, context) {
    const items = asRecords(props.companies);
    if (items.length === 0) return context.editing ? <Hint>Add a company, then projects under it.</Hint> : null;
    return (
      <div className="loom-companies">
        {items.map((company, index) => {
          const name = recordString(company, "name");
          const text = recordString(company, "text");
          const color = chosen(recordString(company, "color"), "");
          const logo = chosen(recordString(company, "logo"), "");
          const projects = asRecords(company.projects);
          const tone = color || "var(--ink)";
          return (
            <section key={`${name}-${index}`} className="loom-company" style={{ "--company-color": tone } as CSSProperties}>
              <div className="loom-company-head">
                <div>
                  <h2 className="loom-company-name" style={{ color: tone }}>
                    {name}
                  </h2>
                  {text ? <p className="loom-company-text">{text}</p> : null}
                </div>
                <LoupiMark className="loom-mark" color={color} logo={logo} />
              </div>
              {projects.length > 0 ? (
                <div className="loom-projects">
                  {projects.map((project, projectIndex) => {
                    const projectName = recordString(project, "name");
                    const projectText = recordString(project, "text");
                    const projectColor = chosen(recordString(project, "color"), color);
                    const projectLogo = chosen(recordString(project, "logo"), logo);
                    const projectTone = projectColor || tone;
                    return (
                      <div key={`${projectName}-${projectIndex}`} className="loom-project">
                        <div>
                          <h3 className="loom-project-name" style={{ color: projectTone }}>
                            {projectName}
                          </h3>
                          {projectText ? <p className="loom-project-text">{projectText}</p> : null}
                        </div>
                        <LoupiMark className="loom-mark loom-mark-small" color={projectColor} logo={projectLogo} />
                      </div>
                    );
                  })}
                </div>
              ) : null}
            </section>
          );
        })}
      </div>
    );
  },
};
