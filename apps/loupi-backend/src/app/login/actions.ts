"use server";

import { headers } from "next/headers";
import { redirect } from "next/navigation";
import { z } from "zod";
import { matchEditor } from "../../auth/credentials";
import { clearSession, startSession } from "../../auth/session";
import { clearLoginFailures, clientAddress, loginLimited, noteLoginFailure } from "../../auth/throttle";

const credentials = z.object({
  email: z.string().trim().email().toLowerCase(),
  password: z.string().min(8),
});

const FAILURE = "That email or password is wrong.";

function fail(): never {
  redirect(`/login?error=${encodeURIComponent(FAILURE)}`);
}

export async function loginAction(formData: FormData) {
  const email = String(formData.get("email") ?? "");
  const password = String(formData.get("password") ?? "");
  const address = clientAddress(await headers());
  const limited = loginLimited(address, email.trim().toLowerCase());
  const parsed = credentials.safeParse({ email, password });
  const user = await matchEditor(parsed.success ? parsed.data.email : "nobody@loupi.invalid", password);
  if (limited || !parsed.success || !user) {
    if (!limited) noteLoginFailure(address, email.trim().toLowerCase());
    fail();
  }
  clearLoginFailures(address, email.trim().toLowerCase());
  await startSession(user.id);
  redirect("/");
}

export async function signOutAction() {
  await clearSession();
  redirect("/login");
}
