# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

.PHONY: $(MAKECMDGOALS)
$(firstword $(MAKECMDGOALS)):
	@+$(MAKE) --no-print-directory $(patsubst template,$(TEMPLATE_GOAL),$(MAKECMDGOALS))
$(filter-out $(firstword $(MAKECMDGOALS)),$(MAKECMDGOALS)):
	@:
