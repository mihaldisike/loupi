import { stampVersionOne, type DocumentMigration } from "./migrate";

export const pageMigrations: readonly DocumentMigration[] = [stampVersionOne];
export const viewMigrations: readonly DocumentMigration[] = [stampVersionOne];
export const snapshotMigrations: readonly DocumentMigration[] = [stampVersionOne];
export const historyMigrations: readonly DocumentMigration[] = [stampVersionOne];
