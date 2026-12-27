#!/bin/sh
# CI only: uploads the built files to GitLab's Generic Package Registry.
# Runs in the publish job. A tag pipeline publishes automatically; on the
# default branch the job is manual (press the play button in the pipeline).
set -eu
cd "$(dirname "$0")/.."

ver="$(sed -n 's/.*"version": *"\([^"]*\)".*/\1/p' vicemod.json | head -1)"
[ -n "$ver" ] || { echo "Can't read the version from vicemod.json" >&2; exit 1; }

base="${CI_API_V4_URL}/projects/${CI_PROJECT_ID}/packages/generic/gtandroidlink/${ver}"
published=0

for f in dist/GTAndroidLink-"$ver".zip dist/GTAndroidLink-"$ver"-manual.zip \
         dist/GTAndroidLink-"$ver"-phone-icon.zip dist/GTAndroidLink-"$ver"-source.zip; do
    [ -f "$f" ] || { echo "missing $f (build job didn't run first?)" >&2; exit 1; }
    name="$(basename "$f")"
    code="$(curl -s -o /dev/null -w '%{http_code}' --retry 3 \
        --header "JOB-TOKEN: ${CI_JOB_TOKEN}" --upload-file "$f" "${base}/${name}")"
    case "$code" in
        200|201) echo "published ${name} -> ${base}/${name}"; published=$((published + 1)) ;;
        409)     echo "${name} was already published at this version" ;;
        *) echo "upload of ${name} failed (HTTP ${code})" >&2; exit 1 ;;
    esac
done

echo "Download them from Deploy > Package Registry, or:"
echo "${base}/GTAndroidLink-${ver}-manual.zip"
echo "Published ${published} new files."
