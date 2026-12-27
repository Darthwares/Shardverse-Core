# Ownership of the official Shardverse core

**Sole code owner and final reviewer — [@Chibionos](https://github.com/Chibionos).** All paths, including workflows and the ownership policy itself, require founder approval. The authoritative assignment is [.github/CODEOWNERS](.github/CODEOWNERS).

Anyone can propose a pull request. The founder decides what enters the official project. Subject specialists can review, propose and test changes. Their approval cannot substitute for founder approval. An independently hosted shard may choose its own maintainers.

| Area | Responsible reviewer | Review focus |
|---|---|---|
| Unreal runtime, configuration, dependencies | Founder | Compatibility, authority and performance |
| Inventory, identity, travel and trading | Founder | Loss, duplication, consent and recovery |
| Creator toolkit, MCP and schemas | Founder | Local permissions and backward compatibility |
| Content and shared assets | Founder | Provenance, rights and original work |
| Automation, ownership and releases | Founder | Privilege, publishing and rollback |
| Documentation, governance and all new paths | Founder | Alignment with the tenets |

## Enforcement and verification

1. Run `node creator/check-owner.mjs` to verify the exact founder rule. Confirm GitHub write access separately. Future maintainers require a founder-approved change to both the rule and the check.
2. Apply the owner file on the base branch. Require a pull request and code-owner approval on main. Dismiss stale approvals when code changes. Block force pushes and deletion. Require passing tests and resolution of discussions. Protect the owner file and workflow definitions under the same rule.
3. Restrict updates to the founder through an appropriate protected-branch or ruleset configuration. Review organization administrators, installed apps, bypass roles, deploy keys and automation separately. An admin who can change protections remains a trusted party. Do not assume an owner file alone provides exclusive control.
4. GitHub prevents self-approval. Have another account submit founder-authored changes for Chibionos to review. No bypass is authorized.
5. Rehearse a contributor change on a test branch with equivalent protections. Confirm a non-owner approval alone cannot merge, a new commit requires fresh review, and direct edits to governance are covered. Record the observed results before announcing enforcement.

See [GitHub code ownership](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/about-code-owners) and [repository rules](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-rulesets/available-rules-for-rulesets).

## Changes to the tenets

Every proposed change to ownership, trust boundaries, persistent data or compatibility needs a short decision record. State the problem, alternatives, affected players, migration, failure behavior, tests and rollback. The founder records acceptance or rejection in the review. Link the accepted record from the affected document. Preserve superseded decisions so later contributors can understand the tradeoff.
