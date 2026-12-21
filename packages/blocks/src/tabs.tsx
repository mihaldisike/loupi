/**
 * Tabs that work without script: one radio per tab, and `.loom-tabbed:has(...)` in chrome.css
 * shows the `[data-panel]` with the same index. Wrap the switch and its panels in `.loom-tabbed`.
 */
export function TabSwitch({ group, labels, label }: { group: string; labels: readonly string[]; label: string }) {
  return (
    <div className="loom-switch" role="tablist" aria-label={label}>
      {labels.map((text, index) => {
        const id = `${group}-${index}`;
        return (
          <span key={id}>
            <input id={id} data-tab={String(index)} type="radio" name={group} defaultChecked={index === 0} />
            <label htmlFor={id}>{text}</label>
          </span>
        );
      })}
    </div>
  );
}

/** A stable radio group name from the tab labels, so two tab sets on one page do not collide. */
export function tabGroup(prefix: string, labels: readonly string[]): string {
  return `${prefix}-${labels.join("-").toLowerCase().replace(/[^a-z0-9]+/g, "")}`;
}
