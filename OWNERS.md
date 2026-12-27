# Ownership of the official Shardverse core

**Sole code owner and final reviewer — [@Chibionos](https://github.com/Chibionos).** Chibionos pushes directly to main. Community changes require founder review on every path, including governance and workflows. The authoritative assignment is [.github/CODEOWNERS](.github/CODEOWNERS).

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
2. Chibionos pushes tested commits directly to main. Do not create a founder PR. This single account holds the explicit pull request exception. Force pushes and branch deletion remain blocked.
3. Community contributors submit pull requests from forks. Require code-owner approval, dismiss approvals after changes and resolve all review threads. CI runs on pushes and pull requests. Review passing checks before accepting a contribution. Checks are advisory so direct pushes can run them after publication.
4. Keep admin enforcement enabled. Review repository settings, organization administrators and app permissions separately. Administrators with permission to change the rules are trusted parties.
5. Verify the live branch protection settings after a governance change. Keep the exception limited to Chibionos until the founder explicitly expands it.

See [GitHub code ownership](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/about-code-owners) and [repository rules](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-rulesets/available-rules-for-rulesets).

## Changes to the tenets

Every proposed change to ownership, trust boundaries, persistent data or compatibility needs a short decision record. State the problem, alternatives, affected players, migration, failure behavior, tests and rollback. The founder records acceptance or rejection in the review or direct commit. Link the accepted record from the affected document. Preserve superseded decisions so later contributors can understand the tradeoff.
