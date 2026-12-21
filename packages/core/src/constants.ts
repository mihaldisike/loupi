/** Last published copies kept per page, newest first. */
export const PUBLISHED_HISTORY_LIMIT = 20;

/**
 * Internal revalidate contract. The HTTP call itself belongs to the Next adapter;
 * core only names the path, header, and body a publisher must send.
 */
export const REVALIDATE_PATH = "/api/revalidate";
export const REVALIDATE_TOKEN_HEADER = "authorization";
