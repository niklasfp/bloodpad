import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import {
  baseSemver,
  isValidReleaseSemver,
  parseManifestFields,
  parseModelFields,
  releaseChannel,
  stampModelMetadata,
  validateReleaseVersion,
} from "./release-version.mjs";

const REPO_ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");

test("strict SemVer validation and channel classification", () => {
  for (const ok of [
    "0.1.0",
    "1.23.456",
    "0.1.0-alpha",
    "0.1.0-alpha1",
    "0.1.0-alpha.1",
    "0.1.0-beta.2",
    "0.1.0-beta-2.rc1",
    "0.1.0-rc.1",
    "0.1.0-rc1",
  ]) {
    assert.equal(isValidReleaseSemver(ok), true, `expected valid: ${ok}`);
  }

  for (const bad of [
    "",
    "v0.1.0",
    "0.1",
    "0.1.0.0",
    "0.1.0-dev.1",
    "0.1.0-nightly",
    "0.1.0-alpha.",
    "0.1.0-alpha-",
    "0.1.0-alpha_1",
    "0.1.0\nversion=9.9.9",
    " 0.1.0",
    "0.1.0 ",
  ]) {
    assert.equal(isValidReleaseSemver(bad), false, `expected invalid: ${bad}`);
  }

  assert.equal(baseSemver("0.1.0"), "0.1.0");
  assert.equal(baseSemver("0.1.0-alpha.1"), "0.1.0");
  assert.equal(releaseChannel("v0.1.0"), "stable");
  assert.equal(releaseChannel("v0.1.0-rc.1"), "prerelease");
});

test("release tag matching against manifest and model single source of truth", () => {
  const base = {
    manifestVersion: "0.1.0",
    manifestToolchain: "0.0.25",
    modelVersion: "0.1.0",
    modelToolchain: "blood 0.0.25",
  };

  assert.deepEqual(validateReleaseVersion({ ...base, tagOrVersion: "v0.1.0" }), {
    tag: "v0.1.0",
    version: "0.1.0",
    baseVersion: "0.1.0",
    channel: "stable",
    prerelease: false,
    toolchain: "0.0.25",
  });

  assert.deepEqual(validateReleaseVersion({ ...base, tagOrVersion: "" }), {
    tag: "v0.1.0",
    version: "0.1.0",
    baseVersion: "0.1.0",
    channel: "stable",
    prerelease: false,
    toolchain: "0.0.25",
  });

  assert.deepEqual(validateReleaseVersion({ ...base, tagOrVersion: "v0.1.0-alpha.1" }), {
    tag: "v0.1.0-alpha.1",
    version: "0.1.0-alpha.1",
    baseVersion: "0.1.0",
    channel: "prerelease",
    prerelease: true,
    toolchain: "0.0.25",
  });

  assert.throws(() =>
    validateReleaseVersion({ ...base, modelVersion: "0.2.0", tagOrVersion: "v0.1.0" }),
  );
  assert.throws(() =>
    validateReleaseVersion({ ...base, modelToolchain: "blood 0.0.26", tagOrVersion: "v0.1.0" }),
  );
  assert.throws(() => validateReleaseVersion({ ...base, tagOrVersion: "v0.2.0" }));
  assert.throws(() => validateReleaseVersion({ ...base, tagOrVersion: "v0.2.0-alpha.1" }));
  assert.throws(() =>
    validateReleaseVersion({
      ...base,
      manifestVersion: "0.1.0-alpha.1",
      modelVersion: "0.1.0-alpha.1",
      tagOrVersion: "v0.1.0",
    }),
  );
  assert.throws(() => validateReleaseVersion({ ...base, tagOrVersion: "v0.1.0-nightly" }));
  assert.throws(() => validateReleaseVersion({ ...base, tagOrVersion: "0.1.0\nextra" }));
});

test("manifest/model parsing and lossless metadata stamping", () => {
  const manifest = `/// BloodPad
Package {
    name: "bloodpad"
    version: "0.1.0"
    toolchain: "0.0.25"
    deps: [
        Dep { name: "ui", source: .Blood }
    ]
}
`;
  assert.deepEqual(parseManifestFields(manifest), {
    version: "0.1.0",
    toolchain: "0.0.25",
  });

  const model = `namespace bloodpad.model
pub const APP_VERSION: str = "0.1.0"
pub const BUILD_GIT_SHA: str = "dev"
pub const BUILD_TOOLCHAIN: str = "blood 0.0.25"
`;
  const stamped = stampModelMetadata(model, "0.1.0-rc.1", "a1b2c3d");
  assert.deepEqual(parseModelFields(stamped), {
    appVersion: "0.1.0-rc.1",
    buildGitSha: "a1b2c3d",
    buildToolchain: "blood 0.0.25",
  });
});

test("repository package.blood and src/app/model.blood stay in single-source-of-truth sync", () => {
  const manifestSrc = fs.readFileSync(path.join(REPO_ROOT, "package.blood"), "utf8");
  const modelSrc = fs.readFileSync(path.join(REPO_ROOT, "src", "app", "model.blood"), "utf8");
  const mf = parseManifestFields(manifestSrc);
  const mdl = parseModelFields(modelSrc);

  const meta = validateReleaseVersion({
    manifestVersion: mf.version,
    manifestToolchain: mf.toolchain,
    modelVersion: mdl.appVersion,
    modelToolchain: mdl.buildToolchain,
    tagOrVersion: `v${mf.version}`,
  });
  assert.equal(meta.version, mf.version);
});
