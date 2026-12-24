# EV-004 — Single-mod template

- Plan item: TEMPLATE-004
- Branch: `template/single-mod-workflow`
- Draft PR: [#5](https://github.com/jay-daniels/template-mods-repo/pull/5)
- Base: `414b76b`
- Status: Verified — static template contract

## 1. Goal and acceptance criteria

Replace the nested monorepo template with a platform-neutral single-mod layout, conventional contribution guidelines, and reproducible delivery checks. All current documentation is English. No modifications to the general template or existing mod repositories.

## 2. Baseline

The prior template stored projects under `projects/<slug>`, duplicated project-level rules, and required a nested-project generator. Independently versioned mods no longer require a monorepo.

## 3. Implementation

`CONTRIBUTING.md` defines source ownership, evidence, Git review, code quality and release gates. The root owns only one mod. `tools/init_mod.py` initializes a new template checkout once and removes only template-maintenance evidence. `tools/validate_layout.py` and `tools/check_tracked_artifacts.py` verify the layout, metadata, Markdown links and Git index. Approved publishing text and images are separated from source and generated packages.

## 4. Verification

Run the layout validator, tracked-artifact checker and Python unit tests, including a fresh temporary template checkout and rejection of repeated initialization. Review the actual staged diff. No game runtime test is applicable to the template.

## 5. Results

The Windows Python layout check passed; the two unit tests cover artifact rejection, positive and negative one-time initialization, post-initialization layout, removal of template-only evidence, and refusal to overwrite an existing project. Git index check passed for 19 tracked entries. No game-specific code, build, or runtime is implied.

## 6. Evaluation and limitations

No game-specific build or installer implementation is included. Each new mod defines its actual delivery contract rather than assuming an engine, language or package type. Existing repositories and their history remain unchanged.

## 7. Closure

See TEMPLATE-004 in [the plan](../MASTER.md); maintainer approved integration on 24 December 2026.
