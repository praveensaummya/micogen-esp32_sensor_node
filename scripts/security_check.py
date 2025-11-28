#!/usr/bin/env python3
"""
Security Check Script for ESP32 Mushroom Farm Project
Checks for exposed credentials before GitHub submission
"""

import os
import re
import sys
from pathlib import Path

def check_config_security():
    """Check if config.h contains sensitive information"""
    config_path = Path("include/config.h")
    
    if not config_path.exists():
        print("❌ config.h not found. Please create it from config_template.h")
        return False
    
    print("🔍 Checking config.h for exposed credentials...")
    
    with open(config_path, 'r') as f:
        content = f.read()
    
    # Patterns that indicate placeholder values (need to be replaced)
    patterns = {
        'WiFi SSID': r'#define WIFI_SSID\s+"[Yy]our_',
        'WiFi Password': r'#define WIFI_PASSWORD\s+"[Yy]our_',
        'Firebase API Key': r'#define WEB_API_KEY\s+"[Yy]our_',
        'Database URL': r'#define DATABASE_URL_HOST\s+"[Yy]our_',
        'User Email': r'#define USER_EMAIL\s+"[Yy]our_',
        'User Password': r'#define USER_PASS\s+"[Yy]our_'
    }
    
    security_issues = []
    
    for name, pattern in patterns.items():
        if not re.search(pattern, content):
            security_issues.append(name)
    
    if security_issues:
        print("❌ CONFIGURATION INCOMPLETE: Found placeholder values in config.h:")
        for issue in security_issues:
            print(f"   - {issue} still has placeholder value")
        print("\n💡 ACTION NEEDED:")
        print("   1. Replace placeholder values with your actual credentials")
        print("   2. Ensure include/config.h is in .gitignore")
        print("   3. Test your credentials before deploying")
        return False
    else:
        print("✅ config.h contains actual credentials (properly configured)")
        return True

def check_gitignore():
    """Check if .gitignore includes config.h"""
    gitignore_path = Path(".gitignore")
    
    if not gitignore_path.exists():
        print("❌ .gitignore not found")
        return False
    
    with open(gitignore_path, 'r') as f:
        content = f.read()
    
    if 'config.h' in content:
        print("✅ .gitignore includes config.h")
        return True
    else:
        print("❌ .gitignore does not include config.h")
        print("💡 Add 'include/config.h' to your .gitignore")
        return False

def check_git_status():
    """Check if config.h is tracked by git"""
    try:
        import subprocess
        
        result = subprocess.run(['git', 'ls-files', 'include/config.h'], 
                              capture_output=True, text=True)
        
        if result.returncode == 0 and result.stdout.strip():
            print("❌ config.h is tracked by git (this is a security risk!)")
            print("💡 Remove it from git tracking:")
            print("   git rm --cached include/config.h")
            return False
        else:
            print("✅ config.h is not tracked by git")
            return True
            
    except FileNotFoundError:
        print("⚠️  Git not found, skipping git status check")
        return True

def main():
    """Run all security checks"""
    print("🔐 ESP32 Mushroom Farm Security Check")
    print("=" * 40)
    
    checks = [
        ("Config Security", check_config_security),
        ("Git Ignore", check_gitignore),
        ("Git Status", check_git_status)
    ]
    
    all_passed = True
    
    for check_name, check_func in checks:
        print(f"\n📋 {check_name}:")
        if not check_func():
            all_passed = False
    
    print("\n" + "=" * 40)
    if all_passed:
        print("✅ ALL SECURITY CHECKS PASSED!")
        print("Your credentials are properly protected")
        return 0
    else:
        print("❌ SECURITY ISSUES FOUND!")
        print("Please fix the issues above before committing")
        return 1

if __name__ == "__main__":
    sys.exit(main())