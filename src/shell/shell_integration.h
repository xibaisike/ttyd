#ifndef TTYD_SHELL_INTEGRATION_H
#define TTYD_SHELL_INTEGRATION_H

// Install shell integration: append sourcing block to the current shell's rc file.
// Returns 0 on success, non-zero on error.
int shell_integration_install(void);

// Uninstall shell integration: remove the marker block from the current shell's rc file.
// Returns 0 on success, non-zero on error.
int shell_integration_uninstall(void);

#endif
