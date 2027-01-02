// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

(function () {
  'use strict';

  var storageKey = 'dmfx-docs-theme';
  var root = document.documentElement;
  var button = null;

  function getStoredTheme() {
    try {
      return window.localStorage.getItem(storageKey);
    } catch (ignoredError) {
      return null;
    }
  }

  function setStoredTheme(theme) {
    try {
      window.localStorage.setItem(storageKey, theme);
    } catch (ignoredError) {
      return;
    }
  }

  function prefersDark() {
    return window.matchMedia &&
      window.matchMedia('(prefers-color-scheme: dark)').matches;
  }

  function resolvedTheme(theme) {
    if (theme === 'dark' || theme === 'light') {
      return theme;
    }

    return prefersDark() ? 'dark' : 'light';
  }

  function updateButton(theme) {
    var activeTheme = resolvedTheme(theme);

    if (!button) {
      return;
    }

    button.setAttribute('aria-pressed', activeTheme === 'dark' ? 'true' : 'false');
    button.textContent = activeTheme === 'dark' ? 'Switch to light theme' : 'Switch to dark theme';
  }

  function applyTheme(theme) {
    if (theme === 'dark' || theme === 'light') {
      root.setAttribute('data-theme', theme);
    } else {
      root.removeAttribute('data-theme');
    }

    root.style.colorScheme = resolvedTheme(theme);
    updateButton(theme);
  }

  function toggleTheme() {
    var nextTheme = resolvedTheme(getStoredTheme()) === 'dark' ? 'light' : 'dark';
    setStoredTheme(nextTheme);
    applyTheme(nextTheme);
  }

  function addToggle() {
    var host = document.querySelector('div.sphinxsidebarwrapper') || document.body;
    var wrapper = document.createElement('div');

    button = document.createElement('button');
    button.type = 'button';
    button.setAttribute('aria-label', 'Toggle dark mode');
    button.addEventListener('click', toggleTheme);

    wrapper.className = 'theme-toggle';
    wrapper.appendChild(button);
    host.insertBefore(wrapper, host.firstChild);

    updateButton(getStoredTheme());
  }

  applyTheme(getStoredTheme());

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', addToggle);
  } else {
    addToggle();
  }

  if (window.matchMedia) {
    var colorSchemeQuery = window.matchMedia('(prefers-color-scheme: dark)');
    var syncAutoTheme = function () {
      if (!getStoredTheme()) {
        applyTheme(null);
      }
    };

    if (colorSchemeQuery.addEventListener) {
      colorSchemeQuery.addEventListener('change', syncAutoTheme);
    } else if (colorSchemeQuery.addListener) {
      colorSchemeQuery.addListener(syncAutoTheme);
    }
  }
}());
