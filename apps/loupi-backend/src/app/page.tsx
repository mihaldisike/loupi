import { redirect } from "next/navigation";
import { readSessionUser } from "../auth/session";

export const dynamic = "force-dynamic";

export default async function AdminHome() {
  if (!(await readSessionUser())) redirect("/login");
  return (
    <main className="loom-home">
      <h1>Publish the website</h1>
      <p>This is the only backend. Open a page, drag blocks into place, then publish. The live site updates with that version.</p>
    </main>
  );
}
