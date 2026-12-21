import { headingStyle, surface } from "../chrome";
import { Hint } from "../hint";
import { countryPages } from "../pages";
import type { BlockDefinition } from "../types";
import { asString } from "../value";

function pageHref(path: string): string {
  return path === "" ? "/" : `/${path}`;
}

export const countryList: BlockDefinition = {
  type: "country-list",
  label: "Country list",
  category: "Content",
  fields: {
    heading: { type: "text", label: "Heading" },
  },
  defaultProps: { heading: "Countries" },
  render(props, _slots, context) {
    const countries = countryPages(context.pages);
    const heading = asString(props.heading);
    return (
      <section>
        {heading ? <h2 className="text-3xl" style={headingStyle(context)}>{heading}</h2> : null}
        {countries.length === 0 ? (
          <p className="mt-4 opacity-70">No country pages yet.</p>
        ) : (
          <div className="mt-4 grid gap-3 sm:grid-cols-2">
            {countries.map((page) => (
              <a key={page.path} className={`${surface} block p-5 text-inherit no-underline`} href={pageHref(page.path)}>
                <span className="text-xl" style={headingStyle(context)}>
                  {page.title}
                </span>
              </a>
            ))}
          </div>
        )}
        {countries.length === 0 && context.editing ? <Hint>Add a country page such as /it.</Hint> : null}
      </section>
    );
  },
};

