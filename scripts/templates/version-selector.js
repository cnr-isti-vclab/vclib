/**
 * Version Selector Script for VCLib Documentation
 * 
 * This script dynamically discovers available documentation versions
 * by checking which directories exist at the same level as the current version,
 * and populates a dropdown menu for version selection.
 */

(function() {
    'use strict';

    /**
     * Resolve the base URL directory where version-selector.js and versions.json reside
     * (e.g., "https://alemuntoni.github.io/vclib/" or "http://localhost:8000/")
     * @returns {URL} Base directory URL
     */
    const baseUrl = (function() {
        const script = document.currentScript ||
            document.querySelector('script[src$="version-selector.js"]');
        if (script && script.src) {
            return new URL('.', script.src);
        }
        return new URL('/', window.location.href);
    })();

    /**
     * Get the base pathname prefix ending with '/' (e.g., "/vclib/" or "/")
     * @returns {string} Base pathname
     */
    function getBasePath() {
        return baseUrl.pathname;
    }

    /**
     * Get the current version from the URL path relative to the docs base path
     * @returns {string} Current version (e.g., 'devel', 'v1.0.0')
     */
    function getCurrentVersion() {
        const path = window.location.pathname;
        const basePath = getBasePath();
        const relativePath = path.startsWith(basePath)
            ? path.slice(basePath.length)
            : path.replace(/^\/+/, '');
        const segments = relativePath.split('/').filter(segment => segment !== '');

        if (segments.length > 0) {
            return segments[0];
        }

        return 'unknown';
    }

    /**
     * Load available versions from the versions.json file
     * @returns {Promise<Array<string>>} Array of available versions
     */
    async function loadVersions() {
        try {
            const versionsUrl = new URL('versions.json', baseUrl);
            const response = await fetch(versionsUrl.toString(), {
                cache: 'no-cache'
            });
            
            if (!response.ok) {
                throw new Error(`Failed to load versions: ${response.status}`);
            }
            
            const data = await response.json();
            return data.versions || [];
        } catch (error) {
            console.warn('Failed to load versions from versions.json:', error);
            return [];
        }
    }

    /**
     * Populate the version dropdown with discovered versions
     * @param {Array<string>} versions Available versions
     */
    function populateVersionDropdown(versions) {
        const dropdown = document.getElementById('version-dropdown');
        if (!dropdown) return;
        
        const currentVersion = getCurrentVersion();
        
        // Clear existing options
        dropdown.innerHTML = '';
        
        // Add versions to dropdown
        versions.forEach(version => {
            const option = document.createElement('option');
            option.value = version;
            option.textContent = version === 'devel' ? 'Development' : version;
            
            if (version === currentVersion) {
                option.selected = true;
            }
            
            dropdown.appendChild(option);
        });
        
        // Add change event listener
        dropdown.addEventListener('change', function() {
            const selectedVersion = this.value;
            if (selectedVersion && selectedVersion !== currentVersion) {
                switchToVersion(selectedVersion);
            }
        });
    }

    /**
     * Switch to a different version
     * @param {string} version Target version
     */
    function switchToVersion(version) {
        const currentPath = window.location.pathname;
        const basePath = getBasePath();
        const currentVersion = getCurrentVersion();

        let newPath;
        const versionPrefix = `${basePath}${currentVersion}/`;
        if (currentPath.startsWith(versionPrefix)) {
            newPath = `${basePath}${version}/${currentPath.slice(versionPrefix.length)}`;
        } else {
            newPath = `${basePath}${version}/`;
        }

        window.location.href = newPath + window.location.search + window.location.hash;
    }

    /**
     * Initialize the version selector
     */
    async function initVersionSelector() {
        try {
            const versions = await loadVersions();
            
            if (versions.length > 1) {
                populateVersionDropdown(versions);
            } else {
                // Hide the version selector if there's only one version
                const versionSelector = document.getElementById('version-selector');
                if (versionSelector) {
                    versionSelector.style.display = 'none';
                }
            }
        } catch (error) {
            console.warn('Failed to initialize version selector:', error);
            
            // Fallback: hide the selector
            const versionSelector = document.getElementById('version-selector');
            if (versionSelector) {
                versionSelector.style.display = 'none';
            }
        }
    }

    // Initialize when the DOM is ready
    if (document.readyState === 'loading') {
        document.addEventListener('DOMContentLoaded', initVersionSelector);
    } else {
        initVersionSelector();
    }

})();
