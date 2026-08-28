import fs from "node:fs";

const required = [
  "ABI.md",
  "ABI.zh-CN.md",
  "ARCHITECTURE.md",
  "ARCHITECTURE.zh-CN.md",
  "CHANGELOG.md",
  "CHANGELOG.zh-CN.md",
  "COMPATIBILITY.md",
  "COMPATIBILITY.zh-CN.md",
  "LICENSE-APACHE",
  "LICENSE-MIT",
  "README.md",
  "README.zh-CN.md",
  "VERSION",
  "pp.toml",
];

for (const path of required) {
  if (!fs.existsSync(path)) {
    throw new Error(`missing required repository file: ${path}`);
  }
}

const version = fs.readFileSync("VERSION", "utf8").trim();
const manifest = fs.readFileSync("pp.toml", "utf8");
if (!manifest.includes(`version = "${version}"`)) {
  throw new Error("VERSION and pp.toml package version differ");
}
if (!manifest.includes('language = "0.4.0"')) {
  throw new Error("osbare v0.1 must use the released pplang 0.4.0 contract");
}

console.log("OSBARE REPOSITORY PASS");
