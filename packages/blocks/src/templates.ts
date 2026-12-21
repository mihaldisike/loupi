import type { BlockNode } from "@loom/core";

export type PageTemplate = {
  id: string;
  name: string;
  description: string;
  blocks: BlockNode[];
};

function layout(id: string, type: string, props: BlockNode["props"], slots?: BlockNode["slots"]): BlockNode {
  return slots ? { id, type, props, slots } : { id, type, props };
}

const byId = new Map<string, PageTemplate>();

export function getPageTemplate(id: string): PageTemplate | undefined {
  return byId.get(id);
}

export const pageTemplates: readonly PageTemplate[] = [
  {
    id: "news-index",
    name: "News index",
    description: "A large headline, then rows of stories. The OpenAI home layout.",
    blocks: [
      {
        id: "news-hero",
        type: "hero",
        props: {
          eyebrow: "Update",
          title: "Headline",
          subtitle: "One sentence under the headline.",
          image: "/media/hall.jpg",
          buttons: [{ label: "Read", href: "/" }],
        },
      },
      {
        id: "news-latest",
        type: "story-list",
        props: {
          heading: "Latest",
          viewAllLabel: "View all",
          viewAllHref: "/",
          items: [
            { title: "First story", kicker: "Note", meta: "Today", href: "/", image: "/media/street.jpg" },
            { title: "Second story", kicker: "Note", meta: "Today", href: "/" },
            { title: "Third story", kicker: "Note", meta: "Today", href: "/" },
          ],
        },
      },
      {
        id: "news-stories",
        type: "card-grid",
        props: {
          cards: [
            { title: "Story", text: "A short summary.", href: "/", image: "/media/archive.jpg" },
            { title: "Story", text: "A short summary.", href: "/", image: "/media/room.jpg" },
            { title: "Story", text: "A short summary.", href: "/", image: "/media/desk.jpg" },
          ],
        },
      },
      {
        id: "news-cta",
        type: "cta",
        props: { title: "Next step", text: "Where this page leads.", label: "Continue", href: "/" },
      },
    ],
  },
  {
    id: "product",
    name: "Product",
    description: "A statement, three points, and questions. The Claude home layout.",
    blocks: [
      {
        id: "product-hero",
        type: "hero",
        props: {
          eyebrow: "",
          title: "A clear line about the work.",
          subtitle: "One sentence on what this is for.",
          image: "/media/hall.jpg",
          buttons: [
            { label: "Start", href: "/" },
            { label: "Contact", href: "/" },
          ],
        },
      },
      {
        id: "product-points",
        type: "card-grid",
        props: {
          cards: [
            { title: "First", text: "What this does.", href: "", image: "/media/archive.jpg" },
            { title: "Second", text: "Who it is for.", href: "", image: "/media/court.jpg" },
            { title: "Third", text: "How to begin.", href: "", image: "/media/desk.jpg" },
          ],
        },
      },
      {
        id: "product-faq",
        type: "faq",
        props: {
          items: [
            { question: "What is this?", answer: "A short answer." },
            { question: "Who is it for?", answer: "A short answer." },
          ],
        },
      },
      {
        id: "product-cta",
        type: "cta",
        props: { title: "Begin", text: "", label: "Continue", href: "/" },
      },
    ],
  },
  {
    id: "pricing",
    name: "Pricing",
    description: "A headline, plan cards, and questions. The Claude plans layout.",
    blocks: [
      {
        id: "pricing-hero",
        type: "hero",
        props: { eyebrow: "", title: "Plans", subtitle: "Choose a way to begin.", image: "/media/hall.jpg", buttons: [] },
      },
      {
        id: "pricing-plans",
        type: "plans",
        props: {
          heading: "",
          plans: [
            { name: "Free", price: "0", detail: "To try it.", features: "A public page\nA contact", label: "Start", href: "/" },
            { name: "Team", price: "—", detail: "For a group.", features: "Everything in Free\nA shared desk", label: "Talk", href: "/" },
            { name: "Organisation", price: "—", detail: "For the whole body.", features: "Everything in Team\nYour own pages", label: "Write", href: "/" },
          ],
        },
      },
      {
        id: "pricing-faq",
        type: "faq",
        props: { items: [{ question: "Can this change later?", answer: "Yes. Edit the page, then publish." }] },
      },
    ],
  },
  {
    id: "article",
    name: "Article",
    description: "A headline and a single piece of writing.",
    blocks: [
      {
        id: "article-hero",
        type: "hero",
        props: { eyebrow: "Note", title: "Title", subtitle: "A deck under the title.", image: "/media/hall.jpg", buttons: [] },
      },
      {
        id: "article-body",
        type: "rich-text",
        props: { html: "<p>Write the page here.</p>" },
      },
      {
        id: "article-cta",
        type: "cta",
        props: { title: "Related", text: "", label: "Back", href: "/" },
      },
    ],
  },
  {
    id: "split",
    name: "Split",
    description: "A headline and two choices.",
    blocks: [
      {
        id: "split-hero",
        type: "hero",
        props: { eyebrow: "", title: "Two ways in", subtitle: "Each path has its own page.", image: "/media/hall.jpg", buttons: [] },
      },
      {
        id: "split-paths",
        type: "two-path-chooser",
        props: {
          leftTitle: "First",
          leftText: "What the first path is.",
          leftImage: "/media/room.jpg",
          leftHref: "/",
          rightTitle: "Second",
          rightText: "What the second path is.",
          rightImage: "/media/hall.jpg",
          rightHref: "/",
        },
      },
    ],
  },
  {
    id: "directory",
    name: "Directory",
    description: "A headline and columns of links. The footer layout from both sites.",
    blocks: [
      {
        id: "directory-hero",
        type: "hero",
        props: { eyebrow: "", title: "Directory", subtitle: "Grouped links.", image: "/media/hall.jpg", buttons: [] },
      },
      {
        id: "directory-links",
        type: "link-columns",
        props: {
          links: [
            { group: "Work", label: "Overview", href: "/" },
            { group: "Work", label: "Notes", href: "/" },
            { group: "People", label: "Desk", href: "/" },
            { group: "People", label: "Contact", href: "/" },
          ],
        },
      },
    ],
  },
  {
    id: "feature",
    name: "Feature",
    description: "A statement, three figures, points, and a quote.",
    blocks: [
      {
        id: "feature-hero",
        type: "hero",
        props: { eyebrow: "", title: "Made for the work", subtitle: "One line on why it exists.", image: "/media/hall.jpg", buttons: [{ label: "Begin", href: "/" }] },
      },
      {
        id: "feature-stats",
        type: "stats",
        props: {
          items: [
            { value: "01", label: "First measure" },
            { value: "02", label: "Second measure" },
            { value: "03", label: "Third measure" },
          ],
        },
      },
      {
        id: "feature-points",
        type: "card-grid",
        props: {
          cards: [
            { title: "Focus", text: "What this keeps simple.", href: "", image: "/media/desk.jpg" },
            { title: "Care", text: "What this looks after.", href: "", image: "/media/room.jpg" },
            { title: "Reach", text: "How people find you.", href: "", image: "/media/street.jpg" },
          ],
        },
      },
      {
        id: "feature-quote",
        type: "quote",
        props: { text: "A sentence from someone who uses it.", name: "Name", role: "Role" },
      },
      {
        id: "feature-cta",
        type: "cta",
        props: { title: "See it", text: "", label: "Continue", href: "/" },
      },
    ],
  },
  {
    id: "showcase",
    name: "Showcase",
    description: "Stories, a quote, and a row of cards.",
    blocks: [
      {
        id: "showcase-hero",
        type: "hero",
        props: { eyebrow: "Selected", title: "Work in view", subtitle: "A short introduction to the set.", image: "/media/hall.jpg", buttons: [] },
      },
      {
        id: "showcase-stories",
        type: "story-list",
        props: {
          heading: "In this set",
          viewAllLabel: "",
          viewAllHref: "",
          items: [
            { title: "First piece", kicker: "Work", meta: "Current", href: "/", image: "/media/street.jpg" },
            { title: "Second piece", kicker: "Work", meta: "Current", href: "/" },
          ],
        },
      },
      {
        id: "showcase-quote",
        type: "quote",
        props: { text: "The line you want remembered.", name: "", role: "" },
      },
      {
        id: "showcase-cards",
        type: "card-grid",
        props: {
          cards: [
            { title: "One", text: "A short note.", href: "", image: "/media/archive.jpg" },
            { title: "Two", text: "A short note.", href: "", image: "/media/court.jpg" },
            { title: "Three", text: "A short note.", href: "", image: "/media/desk.jpg" },
          ],
        },
      },
    ],
  },
  {
    id: "announce",
    name: "Announce",
    description: "A launch headline, a note, and the latest rows.",
    blocks: [
      {
        id: "announce-hero",
        type: "hero",
        props: {
          eyebrow: "New",
          title: "Something just published",
          subtitle: "Say what changed, in one sentence.",
          image: "/media/hall.jpg",
          buttons: [
            { label: "Read", href: "/" },
            { label: "All updates", href: "/" },
          ],
        },
      },
      {
        id: "announce-body",
        type: "rich-text",
        props: { html: "<p>The short version of the announcement.</p>" },
      },
      {
        id: "announce-latest",
        type: "story-list",
        props: {
          heading: "Also new",
          viewAllLabel: "View all",
          viewAllHref: "/",
          items: [
            { title: "Related note", kicker: "Update", meta: "Today", href: "/" },
            { title: "Earlier note", kicker: "Update", meta: "Earlier", href: "/" },
          ],
        },
      },
    ],
  },
  {
    id: "chat",
    name: "Chat",
    description: "A greeting and starter prompts. The empty chat used by ChatGPT, Claude, Gemini, and Grok.",
    blocks: [
      layout("chat-hero", "hero", {
        eyebrow: "",
        title: "Where should we begin?",
        subtitle: "Ask in a sentence. Edit this line to fit the organisation.",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("chat-starters", "card-grid", {
        cards: [
          { title: "Explain", text: "A subject, in plain language.", href: "" },
          { title: "Draft", text: "A note, a letter, or a page.", href: "" },
          { title: "Compare", text: "Two options, side by side.", href: "" },
          { title: "Plan", text: "The next few steps.", href: "" },
        ],
      }),
    ],
  },
  {
    id: "answer",
    name: "Answer",
    description: "A question, the reply, and the sources. The search answer used by Perplexity and Copilot.",
    blocks: [
      layout("answer-hero", "hero", {
        eyebrow: "Question",
        title: "The question goes here",
        subtitle: "One line of context.",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("answer-body", "rich-text", { html: "<p>The short answer.</p>" }),
      layout("answer-sources", "story-list", {
        heading: "Sources",
        viewAllLabel: "",
        viewAllHref: "",
        items: [
          { title: "First source", kicker: "Note", meta: "Today", href: "/" },
          { title: "Second source", kicker: "Note", meta: "Today", href: "/" },
          { title: "Third source", kicker: "Note", meta: "Earlier", href: "/" },
        ],
      }),
    ],
  },
  {
    id: "thread",
    name: "Thread",
    description: "A conversation as a list of turns. A shared chat from ChatGPT, Claude, or Gemini.",
    blocks: [
      layout("thread-hero", "hero", {
        eyebrow: "Conversation",
        title: "Subject of the thread",
        subtitle: "",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("thread-turns", "story-list", {
        heading: "",
        viewAllLabel: "",
        viewAllHref: "",
        items: [
          { title: "The question that opened it", kicker: "You", meta: "", href: "" },
          { title: "The reply, in one line", kicker: "Reply", meta: "", href: "" },
          { title: "The follow-up", kicker: "You", meta: "", href: "" },
        ],
      }),
      layout("thread-reply", "rich-text", { html: "<p>The latest reply, written out.</p>" }),
    ],
  },
  {
    id: "canvas",
    name: "Canvas",
    description: "A conversation beside a document. The split used by Claude artifacts and ChatGPT canvas.",
    blocks: [
      layout("canvas-hero", "hero", {
        eyebrow: "",
        title: "Working title",
        subtitle: "The chat stays on the left. The document stays on the right.",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout(
        "canvas-split",
        "columns",
        { columns: 2 },
        {
          column1: [layout("canvas-chat", "rich-text", { html: "<p>The conversation.</p>" })],
          column2: [layout("canvas-doc", "rich-text", { html: "<h2>Document</h2><p>The piece being written.</p>" })],
        },
      ),
    ],
  },
  {
    id: "models",
    name: "Models",
    description: "A picker of a few choices. The model list used by ChatGPT, Claude, and Gemini.",
    blocks: [
      layout("models-hero", "hero", {
        eyebrow: "",
        title: "Choose a way to work",
        subtitle: "Each card is one option. Rename them.",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("models-grid", "card-grid", {
        cards: [
          { title: "Fast", text: "Short answers, quickly.", href: "/" },
          { title: "Careful", text: "Slower, for harder questions.", href: "/" },
          { title: "Long", text: "For a page or a plan.", href: "/" },
        ],
      }),
    ],
  },
  {
    id: "agents",
    name: "Agents",
    description: "A catalog of helpers. The store used by custom GPTs, Gems, and projects.",
    blocks: [
      layout("agents-hero", "hero", {
        eyebrow: "Library",
        title: "Helpers",
        subtitle: "Each one has a job.",
        image: "/media/hall.jpg",
        buttons: [{ label: "New", href: "/" }],
      }),
      layout("agents-grid", "card-grid", {
        cards: [
          { title: "Writer", text: "Drafts pages and notes.", href: "/" },
          { title: "Reader", text: "Summarises a document.", href: "/" },
          { title: "Desk", text: "Answers questions about the organisation.", href: "/" },
        ],
      }),
    ],
  },
  {
    id: "workspace",
    name: "Workspace",
    description: "A title, instructions, and the files in a project. The project page used by ChatGPT and Claude.",
    blocks: [
      layout("workspace-hero", "hero", {
        eyebrow: "Project",
        title: "Project name",
        subtitle: "What this workspace is for.",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("workspace-instructions", "rich-text", { html: "<p>Instructions for anyone working here.</p>" }),
      layout("workspace-files", "story-list", {
        heading: "Files",
        viewAllLabel: "",
        viewAllHref: "",
        items: [
          { title: "Brief", kicker: "Note", meta: "Current", href: "/" },
          { title: "Notes", kicker: "Note", meta: "Current", href: "/" },
        ],
      }),
    ],
  },
  {
    id: "docs",
    name: "Docs",
    description: "Grouped links and a page of writing. The guide layout used by the OpenAI and Claude developer sites.",
    blocks: [
      layout("docs-hero", "hero", {
        eyebrow: "Guide",
        title: "Start here",
        subtitle: "One page of the guide.",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("docs-nav", "link-columns", {
        links: [
          { group: "Start", label: "Overview", href: "/" },
          { group: "Start", label: "First step", href: "/" },
          { group: "Use", label: "A common task", href: "/" },
          { group: "Use", label: "Limits", href: "/" },
        ],
      }),
      layout("docs-body", "rich-text", { html: "<p>The guide text.</p>" }),
    ],
  },
  {
    id: "research",
    name: "Research",
    description: "A headline and a list of papers or notes. The research index used by OpenAI and Anthropic.",
    blocks: [
      layout("research-hero", "hero", {
        eyebrow: "Research",
        title: "Notes and papers",
        subtitle: "The latest first.",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("research-list", "story-list", {
        heading: "",
        viewAllLabel: "",
        viewAllHref: "",
        items: [
          { title: "A paper", kicker: "Paper", meta: "2026", href: "/" },
          { title: "A note", kicker: "Note", meta: "2026", href: "/" },
          { title: "An earlier paper", kicker: "Paper", meta: "2025", href: "/" },
        ],
      }),
    ],
  },
  {
    id: "changelog",
    name: "Changelog",
    description: "Dated rows of what changed. The release list used across these products.",
    blocks: [
      layout("changelog-hero", "hero", {
        eyebrow: "",
        title: "What changed",
        subtitle: "",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("changelog-rows", "story-list", {
        heading: "",
        viewAllLabel: "",
        viewAllHref: "",
        items: [
          { title: "A new page layout", kicker: "Added", meta: "Today", href: "/" },
          { title: "A clearer headline", kicker: "Changed", meta: "Yesterday", href: "/" },
          { title: "An old section removed", kicker: "Removed", meta: "Last week", href: "/" },
        ],
      }),
    ],
  },
  {
    id: "enterprise",
    name: "Enterprise",
    description: "Figures, three points, and a way to write. The organisation offer used on the product sites.",
    blocks: [
      layout("enterprise-hero", "hero", {
        eyebrow: "Organisations",
        title: "For a whole team",
        subtitle: "What changes when more than one person uses it.",
        image: "/media/hall.jpg",
        buttons: [{ label: "Write to us", href: "mailto:org@loupi.local" }],
      }),
      layout("enterprise-stats", "stats", {
        items: [
          { value: "01", label: "Shared pages" },
          { value: "02", label: "One backend" },
          { value: "03", label: "Publish when ready" },
        ],
      }),
      layout("enterprise-points", "card-grid", {
        cards: [
          { title: "Access", text: "Who can edit, and who can read.", href: "" },
          { title: "Care", text: "What stays private.", href: "" },
          { title: "Rollout", text: "A publish is the update.", href: "" },
        ],
      }),
      layout("enterprise-contact", "contact", {
        heading: "Desk",
        address: "",
        email: "org@loupi.local",
        phone: "",
      }),
    ],
  },
  {
    id: "compare",
    name: "Compare",
    description: "A few columns with what each includes. The plan comparison used on the product sites.",
    blocks: [
      layout("compare-hero", "hero", {
        eyebrow: "",
        title: "Which one",
        subtitle: "The differences, in columns.",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("compare-columns", "plans", {
        heading: "",
        plans: [
          { name: "First", price: "A", detail: "For one person.", features: "A page\nA contact", label: "Choose", href: "/" },
          { name: "Second", price: "B", detail: "For a group.", features: "Everything in First\nShared notes", label: "Choose", href: "/" },
          { name: "Third", price: "C", detail: "For the organisation.", features: "Everything in Second\nYour own site", label: "Choose", href: "/" },
        ],
      }),
    ],
  },
  {
    id: "steps",
    name: "Steps",
    description: "A short sequence. The first-run layout used when an account is new.",
    blocks: [
      layout("steps-hero", "hero", {
        eyebrow: "Start",
        title: "Three steps",
        subtitle: "Then the page is yours to edit.",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("steps-cards", "card-grid", {
        cards: [
          { title: "1. Name it", text: "Give the page a title.", href: "" },
          { title: "2. Write it", text: "Change the text in place.", href: "" },
          { title: "3. Publish", text: "The site updates with that version.", href: "" },
        ],
      }),
    ],
  },
  {
    id: "gallery",
    name: "Gallery",
    description: "A headline and a set of pictures. The image grid used beside chat.",
    blocks: [
      layout("gallery-hero", "hero", {
        eyebrow: "",
        title: "Pictures",
        subtitle: "Add an image address to each frame.",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("gallery-grid", "image-gallery", {
        images: [
          { src: "/media/hall.jpg", alt: "A quiet room" },
          { src: "/media/court.jpg", alt: "A courtyard" },
          { src: "/media/archive.jpg", alt: "An archive" },
        ],
      }),
    ],
  },
  {
    id: "policy",
    name: "Policy",
    description: "A long piece of writing. The legal page these products keep in the footer.",
    blocks: [
      layout("policy-hero", "hero", {
        eyebrow: "",
        title: "Policy",
        subtitle: "The short version, then the detail.",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("policy-body", "rich-text", {
        html: "<h2>What this covers</h2><p>Write the policy here.</p><h2>What we keep</h2><p>Say what is stored, and for how long.</p>",
      }),
    ],
  },
  {
    id: "contact-page",
    name: "Contact",
    description: "An address and the questions people ask first.",
    blocks: [
      layout("contact-hero", "hero", {
        eyebrow: "",
        title: "Write to us",
        subtitle: "",
        image: "/media/hall.jpg",
        buttons: [],
      }),
      layout("contact-card", "contact", {
        heading: "Desk",
        address: "",
        email: "org@loupi.local",
        phone: "",
      }),
      layout("contact-faq", "faq", {
        items: [
          { question: "Who reads this?", answer: "The organisation." },
          { question: "How soon?", answer: "When someone is at the desk." },
        ],
      }),
    ],
  },
  {
    id: "blank",
    name: "Blank",
    description: "An empty page. Add blocks yourself.",
    blocks: [],
  },
];

for (const template of pageTemplates) {
  if (byId.has(template.id)) throw new Error(`Duplicate page template "${template.id}".`);
  byId.set(template.id, template);
}
