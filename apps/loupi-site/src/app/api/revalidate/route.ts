import { timingSafeEqual } from "node:crypto";
import { REVALIDATE_TOKEN_HEADER } from "@loom/core";
import { revalidateToken } from "@loupi/shared";
import { revalidatePath } from "next/cache";
import { NextResponse } from "next/server";
import { z } from "zod";

const bodySchema = z.object({
  siteId: z.string().min(1),
  paths: z.array(z.string().min(1)).min(1),
});

function authorized(header: string, token: string): boolean {
  const left = Buffer.from(header);
  const right = Buffer.from(`Bearer ${token}`);
  return left.length === right.length && timingSafeEqual(left, right);
}

function publicPath(value: string): boolean {
  return value.startsWith("/") && !value.includes("..") && !value.includes("//") && !value.includes("\\");
}

export async function POST(request: Request) {
  const token = revalidateToken();
  const header = request.headers.get(REVALIDATE_TOKEN_HEADER) ?? "";
  if (!token || !authorized(header, token)) {
    return NextResponse.json({ ok: false }, { status: 401 });
  }
  const parsed = bodySchema.safeParse(await request.json().catch(() => null));
  if (!parsed.success) return NextResponse.json({ ok: false }, { status: 400 });
  if (parsed.data.siteId !== process.env.LOOM_SITE) {
    return NextResponse.json({ ok: false }, { status: 403 });
  }
  if (parsed.data.paths.some((path) => !publicPath(path))) {
    return NextResponse.json({ ok: false }, { status: 400 });
  }
  for (const path of parsed.data.paths) revalidatePath(path);
  return NextResponse.json({ ok: true });
}
