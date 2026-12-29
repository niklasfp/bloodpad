#!/usr/bin/env node
// Release version validation, single-source-of-truth sync checking, and build metadata stamping
// for BloodPad (`package.blood` <-> `src/app/model.blood`).
//
// Usage:
//   node packaging/release-version.mjs verify [--tag <vX.Y.Z>] [--dry-run-version <X.Y.Z>] [--github-output <FILE>] [--repo <DIR>]
//   node packaging/release-version.mjs stamp --version <X.Y.Z> [--sha <SHORT_SHA>] [--repo <DIR>]

import fs from "node:fs";
import path from "node:path";
import { pathToFileURL } from "node:url";

export const SEMVER_RE =
  /^[0-9]+\.[0-9]+\.[0-9]+(-(alpha|beta|rc)([0-9]+|([.-][0-9A-Za-z]+)+)?)?$/;

export function isValidReleaseSemver(version) {
  if (typeof version !== "string" || version.length === 0) return false;
  if (version.includes("\n") || version.includes("\r")) return false;
  return SEMVER_RE.test(version);
}

export function baseSemver(version) {
  const dash = version.indexOf("-");
  return dash === -1 ? version : version.slice(0, dash);
}

export function releaseChannel(versionOrTag) {
  return /-(alpha|beta|rc)/.test(versionOrTag) ? "prerelease" : "stable";
}

export function parseManifestFields(manifestSrc) {
  let version = "";
  let toolchain = "";
  for (const rawLine of manifestSrc.split(/\r?\n/)) {
    const line = rawLine.trim();
    if (line.startsWith("//")) continue;
    if (/^(deps|test_deps|batches):/.test(line)) break;
    if (!version) {
      const m = line.match(/^version:\s*"([^"]+)"/);
      if (m) version = m[1];
    }
    if (!toolchain) {
      const m = line.match(/^toolchain:\s*"([^"]+)"/);
      if (m) toolchain = m[1];
    }
  }
  return { version, toolchain };
}

export function parseModelFields(modelSrc) {
  let appVersion = "";
  let buildGitSha = "";
  let buildToolchain = "";
  for (const rawLine of modelSrc.split(/\r?\n/)) {
    const line = rawLine.trim();
    if (line.startsWith("//")) continue;
    if (!appVersion) {
      const m = line.match(/^pub const APP_VERSION:\s*str\s*=\s*"([^"]+)"/);
      if (m) appVersion = m[1];
    }
    if (!buildGitSha) {
      const m = line.match(/^pub const BUILD_GIT_SHA:\s*str\s*=\s*"([^"]+)"/);
      if (m) buildGitSha = m[1];
    }
    if (!buildToolchain) {
      const m = line.match(/^pub const BUILD_TOOLCHAIN:\s*str\s*=\s*"([^"]+)"/);
      if (m) buildToolchain = m[1];
    }
  }
  return { appVersion, buildGitSha, buildToolchain };
}

export function validateReleaseVersion({
  manifestVersion,
  manifestToolchain,
  modelVersion,
  modelToolchain,
  tagOrVersion = "",
}) {
  if (!manifestVersion || !isValidReleaseSemver(manifestVersion)) {
    throw new Error(
      `package.blood version ('${manifestVersion}') is not a valid SemVer release version`,
    );
  }
  if (!manifestToolchain) {
    throw new Error("Could not parse pinned toolchain from package.blood");
  }
  if (manifestVersion !== modelVersion) {
    throw new Error(
      `package.blood (${manifestVersion}) and src/app/model.blood APP_VERSION (${modelVersion}) must match`,
    );
  }
  if (modelToolchain !== `blood ${manifestToolchain}`) {
    throw new Error(
      `package.blood toolchain (${manifestToolchain}) and src/app/model.blood BUILD_TOOLCHAIN (${modelToolchain}) must match`,
    );
  }

  let candidate = tagOrVersion;
  if (!candidate) {
    candidate = manifestVersion;
  } else if (candidate.startsWith("v")) {
    candidate = candidate.slice(1);
  }

  if (!isValidReleaseSemver(candidate)) {
    throw new Error(
      `Tag (v${candidate}) must use SemVer vX.Y.Z or a prerelease tag like vX.Y.Z-alpha, vX.Y.Z-alpha.1, vX.Y.Z-beta.1, or vX.Y.Z-rc.1`,
    );
  }

  const tagBase = baseSemver(candidate);
  const manifestBase = baseSemver(manifestVersion);
  const exactMatch = candidate === manifestVersion;
  const prereleaseBaseMatch =
    candidate !== tagBase && tagBase === manifestBase;

  if (!exactMatch && !prereleaseBaseMatch) {
    throw new Error(
      `Tag version (${candidate}) does not match package.blood (${manifestVersion}). Stable tags must match exactly; alpha/beta/rc prerelease tags must share the X.Y.Z base version (${manifestBase}).`,
    );
  }

  const tag = `v${candidate}`;
  const channel = releaseChannel(tag);
  return {
    tag,
    version: candidate,
    baseVersion: tagBase,
    channel,
    prerelease: channel === "prerelease",
    toolchain: manifestToolchain,
  };
}

export function stampModelMetadata(modelSrc, version, gitSha = "") {
  if (!isValidReleaseSemver(version)) {
    throw new Error(`Refusing to stamp invalid SemVer version '${version}'`);
  }
  if (gitSha && /[\r\n"]/.test(gitSha)) {
    throw new Error(`Refusing to stamp invalid git SHA '${gitSha}'`);
  }

  let verReplaced = false;
  let shaReplaced = false;
  const eol = modelSrc.includes("\r\n") ? "\r\n" : "\n";
  const hasTrailingNewline = modelSrc.endsWith("\n");
  const lines = modelSrc.split(/\r?\n/);
  if (hasTrailingNewline && lines.length > 0 && lines[lines.length - 1] === "") {
    lines.pop();
  }

  const out = lines.map((line) => {
    if (!verReplaced && /^pub const APP_VERSION:\s*str\s*=\s*"[^"]*"/.test(line)) {
      verReplaced = true;
      return `pub const APP_VERSION: str = "${version}"`;
    }
    if (
      gitSha &&
      !shaReplaced &&
      /^pub const BUILD_GIT_SHA:\s*str\s*=\s*"[^"]*"/.test(line)
    ) {
      shaReplaced = true;
      return `pub const BUILD_GIT_SHA: str = "${gitSha}"`;
    }
    return line;
  });

  if (!verReplaced) {
    throw new Error("Could not find `pub const APP_VERSION: str = ...` in src/app/model.blood");
  }
  if (gitSha && !shaReplaced) {
    throw new Error("Could not find `pub const BUILD_GIT_SHA: str = ...` in src/app/model.blood");
  }

  return out.join(eol) + (hasTrailingNewline ? eol : "");
}

function parseArgs(argv) {
  const cmd = argv[0] || "";
  const opts = {};
  for (let i = 1; i < argv.length; i += 1) {
    const arg = argv[i];
    if (arg === "-h" || arg === "--help") {
      opts.help = true;
    } else if (arg.startsWith("--")) {
      const key = arg.slice(2);
      const val = argv[i + 1];
      if (val === undefined) {
        throw new Error(`${arg} requires a value`);
      }
      opts[key] = val;
      i += 1;
    } else {
      throw new Error(`Unknown argument: ${arg}`);
    }
  }
  return { cmd, opts };
}

function usage() {
  return `Usage:
  node packaging/release-version.mjs verify [--tag <vX.Y.Z>] [--dry-run-version <X.Y.Z>] [--github-output <FILE>] [--repo <DIR>]
  node packaging/release-version.mjs stamp --version <X.Y.Z> [--sha <SHORT_SHA>] [--repo <DIR>]
`;
}

function main(argv) {
  const { cmd, opts } = parseArgs(argv);
  if (opts.help || !cmd) {
    process.stdout.write(usage());
    return 0;
  }

  const repoDir = path.resolve(opts.repo || ".");
  const manifestPath = path.join(repoDir, "package.blood");
  const modelPath = path.join(repoDir, "src", "app", "model.blood");

  const manifestSrc = fs.readFileSync(manifestPath, "utf8");
  const modelSrc = fs.readFileSync(modelPath, "utf8");
  const mf = parseManifestFields(manifestSrc);
  const mdl = parseModelFields(modelSrc);

  if (cmd === "verify") {
    let tagOrVersion = "";
    if (opts["dry-run-version"] !== undefined && opts["dry-run-version"] !== "") {
      if (opts["dry-run-version"].startsWith("v")) {
        throw new Error(
          `Dry-run version ('${opts["dry-run-version"]}') must omit the leading 'v' (e.g. '0.1.0-rc.1')`,
        );
      }
      tagOrVersion = opts["dry-run-version"];
    } else if (opts.tag !== undefined && opts.tag !== "") {
      tagOrVersion = opts.tag;
    }

    const meta = validateReleaseVersion({
      manifestVersion: mf.version,
      manifestToolchain: mf.toolchain,
      modelVersion: mdl.appVersion,
      modelToolchain: mdl.buildToolchain,
      tagOrVersion,
    });

    const lines = [
      `tag=${meta.tag}`,
      `version=${meta.version}`,
      `base_version=${meta.baseVersion}`,
      `channel=${meta.channel}`,
      `prerelease=${meta.prerelease}`,
      `toolchain=${meta.toolchain}`,
    ];
    process.stdout.write(`${lines.join("\n")}\n`);

    if (opts["github-output"]) {
      const ghLines = [
        `tag=${meta.tag}`,
        `version=${meta.version}`,
        `channel=${meta.channel}`,
        `toolchain=${meta.toolchain}`,
      ];
      fs.appendFileSync(opts["github-output"], `${ghLines.join("\n")}\n`, "utf8");
    }
    return 0;
  }

  if (cmd === "stamp") {
    if (!opts.version) {
      throw new Error("stamp requires --version <X.Y.Z>");
    }
    const meta = validateReleaseVersion({
      manifestVersion: mf.version,
      manifestToolchain: mf.toolchain,
      modelVersion: mdl.appVersion,
      modelToolchain: mdl.buildToolchain,
      tagOrVersion: opts.version,
    });
    const sha = opts.sha || "";
    const stamped = stampModelMetadata(modelSrc, meta.version, sha);
    const verified = parseModelFields(stamped);
    if (verified.appVersion !== meta.version) {
      throw new Error(`Post-stamp check failed for APP_VERSION (${verified.appVersion})`);
    }
    if (sha && verified.buildGitSha !== sha) {
      throw new Error(`Post-stamp check failed for BUILD_GIT_SHA (${verified.buildGitSha})`);
    }
    fs.writeFileSync(modelPath, stamped, "utf8");
    process.stdout.write(
      `Stamped ${path.relative(repoDir, modelPath)}: version=${meta.version} (${meta.channel})${sha ? `, sha=${sha}` : ""}\n`,
    );
    return 0;
  }

  throw new Error(`Unknown command: ${cmd}`);
}

const isEntrypoint =
  process.argv[1] && import.meta.url === pathToFileURL(path.resolve(process.argv[1])).href;

if (isEntrypoint) {
  try {
    process.exit(main(process.argv.slice(2)));
  } catch (err) {
    process.stderr.write(`release-version error: ${err.message}\n`);
    process.exit(1);
  }
}
