#!/usr/bin/env node
import { readFileSync, mkdirSync } from 'node:fs';
import { join } from 'node:path';
import { chromium } from 'playwright';

const args = process.argv.slice(2);
const value = (flag, fallback) => {
  const at = args.indexOf(flag);
  return at >= 0 ? args[at + 1] : fallback;
};
const url = value('--url', 'http://127.0.0.1:18765/ui/');
const shotlist = value('--shotlist', 'docs/v27/VISUAL_SHOTLIST.json');
const out = value('--out', 'docs/screenshots/v27');
const spec = JSON.parse(readFileSync(shotlist, 'utf8'));
mkdirSync(out, { recursive: true });
mkdirSync(join(out, 'aria'), { recursive: true });

const browser = await chromium.launch({ headless: true });
const context = await browser.newContext({
  locale: spec.locale,
  timezoneId: spec.timezoneId,
  deviceScaleFactor: spec.deviceScaleFactor,
  viewport: { width: 1280, height: 800 },
});
const page = await context.newPage();

for (const shot of spec.shots) {
  await page.setViewportSize({ width: shot.width, height: shot.height });
  await page.emulateMedia({
    colorScheme: shot.colorScheme,
    reducedMotion: shot.reducedMotion,
  });
  await page.goto(url, { waitUntil: 'networkidle' });
  await page.evaluate((theme) => localStorage.setItem('hcs_studio_theme', theme), shot.theme);
  await page.reload({ waitUntil: 'networkidle' });
  await page.evaluate(() => document.fonts.ready);
  await page.mouse.move(-1, -1);
  await page.waitForTimeout(100);
  await page.screenshot({
    path: join(out, `${shot.name}.png`),
    animations: spec.animations,
    caret: spec.caret,
    scale: spec.scale,
  });
  if (shot.aria) {
    const snapshot = await page.locator('body').ariaSnapshot();
    const ariaPath = join(out, 'aria', `${shot.name}.aria.yml`);
    const { writeFileSync } = await import('node:fs');
    writeFileSync(ariaPath, snapshot, 'utf8');
  }
  console.log(`CAPTURE_PASS ${shot.name} ${shot.width}x${shot.height} theme=${shot.theme}`);
}

await browser.close();
console.log('VISUAL_CAPTURE_PASS');
