SUBDIRS = src

EXTRA_DIST = socks-tray.spec.in \
			 LICENSE

dist-hook:
	for specfile in *.spec; do \
		if test -f $$specfile; then \
			cp -p $$specfile $(distdir); \
		fi \
	done

RPMDIR = ${PWD}
RPMRESULTDIR = rpmbuild
rpm: dist-bzip2
	rpmbuild \
		--clean \
		--define "_sourcedir $(RPMDIR)" \
		--define "_specdir $(RPMDIR)" \
		--define "_builddir $(RPMDIR)" \
		--define "_srcrpmdir $(RPMDIR)/$(RPMRESULTDIR)" \
		--define "_rpmdir $(RPMDIR)/$(RPMRESULTDIR)" \
		-ba socks-tray.spec

clean-local:
	-rm -f *.list
	-rm -rf $(RPMRESULTDIR)
