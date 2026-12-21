import { redirect } from "next/navigation";
import { readSessionUser } from "../../auth/session";
import { loginAction } from "./actions";

export const dynamic = "force-dynamic";

export default async function LoginPage({ searchParams }: { searchParams: Promise<{ error?: string }> }) {
  if (await readSessionUser()) redirect("/");
  const { error } = await searchParams;
  return (
    <main className="loom-login">
      <form action={loginAction} className="loom-panel">
        <h1>Sign in</h1>
        <p>Admins and staff. Subscribers sign in on the club.</p>
        {error ? <p className="loom-form-error">{error}</p> : null}
        <label>
          Email
          <input className="loom-field" name="email" type="email" autoComplete="username" required />
        </label>
        <label>
          Password
          <input className="loom-field" name="password" type="password" autoComplete="current-password" minLength={8} required />
        </label>
        <button className="loom-primary" type="submit">
          Sign in
        </button>
      </form>
    </main>
  );
}
