"""Parse plugin metadata for plugin_dependencies

.. note:: This program is free software; you can redistribute it and/or modify
     it under the terms of the GNU General Public License as published by
     the Free Software Foundation; either version 2 of the License, or
     (at your option) any later version.

"""

__author__ = "elpaso@itopen.it"
__date__ = "2018-05-29"
__copyright__ = "Copyright 2018, GISCE-TI S.L."

import configparser
import re
from enum import Enum
from typing import Optional, Self

from qgis.utils import metadataParser, updateAvailablePlugins

from . import installer as plugin_installer
from .version_compare import compareVersions


class RequiredVersion:
    """
    Define a plugin dependency required version using ==, >=, or > operator
    """

    class Operator(Enum):
        """
        Version comparison operator
        """

        EQUAL = (1,)  # ==
        GREATER_THAN = (2,)  # >
        GREATER_THAN_OR_EQUAL = 3  # >=

    dependency_pattern = re.compile(r"(.*)\s*(==|>=|>)\s*(.*)")
    operators = {
        "==": Operator.EQUAL,
        ">": Operator.GREATER_THAN,
        ">=": Operator.GREATER_THAN_OR_EQUAL,
    }

    def __init__(self, name: str, operator: Operator, version: str):
        """
        Constructor based on dependency name, version comparison operator and required version
        """
        self.mName = name
        self.mOperator = operator
        self.mVersion = version

    def getName(self) -> str:
        """
        Returns dependency name
        """
        return self.mName

    def getVersion(self) -> str:
        """
        Returns dependency version
        """
        return self.mVersion

    def getOperator(self) -> str:
        """
        Returns dependency operator
        """
        return self.mOperator

    def isCompatible(self, version: str) -> bool:
        """
        Returns True if given version is compatible with this required version
        """
        if not version or not self.mVersion:
            return False

        if self.mOperator == RequiredVersion.Operator.EQUAL:
            return compareVersions(version, self.mVersion) == 0

        elif self.mOperator == RequiredVersion.Operator.GREATER_THAN:
            return compareVersions(version, self.mVersion) == 1

        elif self.mOperator == RequiredVersion.Operator.GREATER_THAN_OR_EQUAL:
            return compareVersions(version, self.mVersion) < 2

    @classmethod
    def fromString(cls, dependency: str) -> Self:
        """
        Returns RequiredVersion built upon dependency string description. Examples
        XXX>2.3
        YYY==2.4
        ZZZ>=3.5
        """
        m = cls.dependency_pattern.match(dependency)
        if m:
            name, str_operator, version = m.groups()
            if str_operator not in cls.operators:
                return None

            operator = cls.operators[str_operator]
            return RequiredVersion(name.strip(), operator, version.strip())
        else:
            return None

    @classmethod
    def operatorToString(cls, operator: Operator) -> str:
        """
        Returns string description of operator
        """
        return next(
            (strOp for strOp, op in cls.operators.items() if op == operator), None
        )


def get_plugin_dependencies(plugin_id: str) -> dict[str, Optional[RequiredVersion]]:
    """
    Returns all plugin dependencies for given plugin as a dictionary where key is the plugin name
    and value is a RequiredVersion object
    """
    result = {}
    try:
        parser = metadataParser()[plugin_id]
        plugin_deps = parser.get("general", "plugin_dependencies")
    except (configparser.NoOptionError, configparser.NoSectionError, KeyError):
        return result

    for dep in plugin_deps.split(","):
        if not dep:
            continue

        version_required = RequiredVersion.fromString(dep)
        if version_required:
            name, version_required = version_required.getName(), version_required
        else:
            name, version_required = dep.strip(), None

        result[name] = version_required

    return result


def __plugin_name_map(plugin_data_values):
    return {plugin["name"]: plugin["id"] for plugin in plugin_data_values}


def find_dependencies(
    plugin_id, plugin_data=None, plugin_deps=None, installed_plugins=None
):
    """Finds the plugin dependencies and checks if they can be installed or upgraded

    :param plugin_id: plugin id
    :type plugin_id: str
    :param plugin_data: for testing only: dictionary of plugin data from the repo, defaults to None
    :param plugin_data: dict, optional
    :param plugin_deps: for testing only: dict of plugin id -> version_required, parsed from metadata value for "plugin_dependencies", defaults to None
    :param plugin_deps: dict, optional
    :param installed_plugins: for testing only: dict of plugin id -> version_installed
    :param installed_plugins: dict, optional
    :return: result dictionaries keyed by plugin name with: to_install, to_upgrade, not_found
    :rtype: tuple of dicts
    """

    to_install = {}
    to_upgrade = {}
    not_found = {}

    if plugin_deps is None or installed_plugins is None:
        updateAvailablePlugins()

    if plugin_deps is None:
        plugin_deps = get_plugin_dependencies(plugin_id)

    if installed_plugins is None:
        metadata_parser = metadataParser()
        installed_plugins = {
            metadata_parser[k].get("general", "name"): metadata_parser[k].get(
                "general", "version"
            )
            for k, v in metadata_parser.items()
        }

    if plugin_data is None:
        plugin_data = plugin_installer.plugins.all()

    plugins_map = __plugin_name_map(plugin_data.values())

    # Review all dependencies
    for name, version_required in plugin_deps.items():
        try:
            p_id = plugins_map[name]
        except KeyError:
            not_found.update(
                {
                    name: {
                        "id": None,
                        "version_installed": None,
                        "version_required": None,
                        "version_available": None,
                        "use_stable_version": None,
                        "action": None,
                        "error": "missing_id",
                    }
                }
            )
            continue

        # No need to print operator if it's ==, it's implied by the 'Required' label
        str_version_required = None
        if version_required:
            str_version_required = (
                (RequiredVersion.operatorToString(version_required.getOperator()) + " ")
                if version_required.getOperator() != RequiredVersion.Operator.EQUAL
                else ""
            ) + version_required.getVersion()

        affected_plugin = dict(
            {
                "id": p_id,
                # "version_installed": installed_plugins.get(p_id, {}).get('installed_plugins', None),
                "version_installed": installed_plugins.get(name, None),
                "version_required": str_version_required,
                "version_available": plugin_data[p_id].get("version_available", None),
                "use_stable_version": True,  # Prefer stable by default
                "action": None,
            }
        )
        version_available_stable = plugin_data[p_id].get(
            "version_available_stable", None
        )
        version_available_experimental = plugin_data[p_id].get(
            "version_available_experimental", None
        )

        if version_required is not None and version_required.isCompatible(
            version_available_stable
        ):
            affected_plugin["version_available"] = version_available_stable
            affected_plugin["use_stable_version"] = True
        elif version_required is not None and version_required.isCompatible(
            version_available_experimental
        ):
            affected_plugin["version_available"] = version_available_experimental
            affected_plugin["use_stable_version"] = False
        elif version_required is None:
            if version_available_stable:  # None if not found, "" if not offered
                # Prefer the stable version, if any
                affected_plugin["version_available"] = version_available_stable
                affected_plugin["use_stable_version"] = True
            else:  # The only available version is experimental
                affected_plugin["version_available"] = version_available_experimental
                affected_plugin["use_stable_version"] = False

        # Install is needed
        if name not in installed_plugins:
            affected_plugin["action"] = "install"
            destination_list = to_install
        # Upgrade is needed when
        # - required version > installed version
        # - required version == installed version but we require a greater version (GREATER_THAN operator)
        elif version_required is not None and (
            compareVersions(installed_plugins[name], version_required.getVersion()) == 2
            or (
                version_required.getOperator() == RequiredVersion.Operator.GREATER_THAN
                and compareVersions(
                    installed_plugins[name], version_required.getVersion()
                )
                == 0
            )
        ):
            affected_plugin["action"] = "upgrade"
            destination_list = to_upgrade
        # TODO @elpaso: review installed but not activated
        # No action is needed
        else:
            continue

        if version_required is None or version_required.isCompatible(
            affected_plugin["version_available"]
        ):
            destination_list.update({name: affected_plugin})
        else:
            affected_plugin["error"] = "unavailable {}".format(
                affected_plugin["action"]
            )
            not_found.update({name: affected_plugin})

    return to_install, to_upgrade, not_found
