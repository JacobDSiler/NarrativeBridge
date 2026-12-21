/**
 * Our Kitchen — Gemini API Proxy Worker
 * ──────────────────────────────────────
 * Deploy via Cloudflare dashboard (no CLI needed):
 *   1. Workers & Pages → Create → Create Worker → Deploy
 *   2. Edit Code → paste this file → Deploy
 *   3. Settings → Variables and Secrets → Add Secret
 *      Name: GEMINI_KEY   Value: your Gemini API key
 *
 * Endpoints:
 *   GET  /        → health check (returns "OK")
 *   GET  /test    → confirms GEMINI_KEY is set (safe, doesn't call Gemini)
 *   POST /gemini  → proxy to Gemini 2.5 Flash
 */

const GEMINI_MODEL = 'gemini-2.5-flash';
const GEMINI_BASE  = 'https://generativelanguage.googleapis.com/v1beta/models';

const ALLOWED_ORIGINS = [
  'https://kitchen.jacobsiler.com',
  'https://jacobsiler.com',
  'http://localhost',
  'http://localhost:3000',
  'http://127.0.0.1',
];

function isAllowedOrigin(origin) {
  if (!origin) return true;
  if (origin.endsWith('.jacobsiler.com')) return true;
  if (origin.endsWith('.jacobdsiler.com')) return true;
  if (origin === 'https://jacobsiler.com') return true;
  if (origin === 'https://jacobdsiler.com') return true;
  if (origin === 'https://jacobdsiler.github.io') return true;
  if (origin === 'https://jacobsiler.github.io') return true;
  if (origin.endsWith('.workers.dev')) return true;
  if (origin.endsWith('.pages.dev')) return true;
  if (origin.startsWith('http://localhost')) return true;
  if (origin.startsWith('http://127.0.0.1')) return true;
  return false;
}

function corsHeaders(origin) {
  const allowOrigin = (origin && isAllowedOrigin(origin)) ? origin : ALLOWED_ORIGINS[0];
  return {
    'Access-Control-Allow-Origin': allowOrigin,
    'Access-Control-Allow-Methods': 'GET, POST, OPTIONS',
    'Access-Control-Allow-Headers': 'Content-Type, X-NarrativeBridge-Key',
    'Access-Control-Max-Age': '86400',
  };
}

function json(data, status = 200, origin = '') {
  return new Response(JSON.stringify(data), {
    status,
    headers: { 'Content-Type': 'application/json', ...corsHeaders(origin) },
  });
}

const rateCounts = new Map();
function isRateLimited(ip) {
  const now = Date.now();
  const windowMs = 60 * 60 * 1000;
  const limit = 120;
  const entry = rateCounts.get(ip) || { count: 0, windowStart: now };
  if (now - entry.windowStart > windowMs) { entry.count = 1; entry.windowStart = now; }
  else { entry.count++; }
  rateCounts.set(ip, entry);
  return entry.count > limit;
}

export default {
  async fetch(request, env) {
    const origin = request.headers.get('Origin') || '';
    const url = new URL(request.url);

    if (request.method === 'OPTIONS') {
      return new Response(null, { status: 204, headers: corsHeaders(origin) });
    }

    if (url.pathname === '/' || url.pathname === '') {
      return new Response('Our Kitchen Gemini Worker — OK', {
        headers: { 'Content-Type': 'text/plain', ...corsHeaders(origin) }
      });
    }

    if (url.pathname === '/test') {
      const hasKey = !!(env.GEMINI_KEY);
      return json({
        status: 'ok',
        keyConfigured: hasKey,
        model: GEMINI_MODEL,
        message: hasKey ? 'Worker is ready.' : 'WARNING: GEMINI_KEY secret is not set!',
      }, 200, origin);
    }

    // Recipe URL import
    if (url.pathname === '/fetch-recipe' && request.method === 'POST') {
      const ip2 = request.headers.get('CF-Connecting-IP') || 'unknown';
      if (isRateLimited(ip2)) {
        return json({ error: 'Rate limit exceeded. Please try again later.' }, 429, origin);
      }

      let body2;
      try { body2 = await request.json(); }
      catch { return json({ error: 'Invalid JSON body.' }, 400, origin); }

      const { recipeUrl } = body2;
      if (!recipeUrl || typeof recipeUrl !== 'string') {
        return json({ error: 'Missing "recipeUrl" field.' }, 400, origin);
      }

      let parsedUrl;
      try { parsedUrl = new URL(recipeUrl); }
      catch { return json({ error: 'Invalid URL.' }, 400, origin); }
      if (!['http:', 'https:'].includes(parsedUrl.protocol)) {
        return json({ error: 'Only http/https URLs are supported.' }, 400, origin);
      }

      let pageText;
      try {
        const pageRes = await fetch(recipeUrl, {
          headers: {
            'User-Agent': 'Mozilla/5.0 (compatible; OurKitchenBot/1.0)',
            'Accept': 'text/html,application/xhtml+xml',
            'Accept-Language': 'en-US,en;q=0.9',
          },
          redirect: 'follow',
          cf: { timeout: 15 },
        });
        if (!pageRes.ok) {
          return json({ error: `Could not fetch that page (HTTP ${pageRes.status}).` }, 502, origin);
        }
        const html = await pageRes.text();
        pageText = html
          .replace(/<script[^>]*>[\s\S]*?<\/script>/gi, ' ')
          .replace(/<style[^>]*>[\s\S]*?<\/style>/gi, ' ')
          .replace(/<[^>]+>/g, ' ')
          .replace(/&nbsp;/g, ' ')
          .replace(/&amp;/g, '&')
          .replace(/&lt;/g, '<')
          .replace(/&gt;/g, '>')
          .replace(/&quot;/g, '"')
          .replace(/&#39;/g, "'")
          .replace(/\s{2,}/g, ' ')
          .trim()
          .substring(0, 12000);
      } catch (e) {
        return json({ error: 'Failed to fetch that URL: ' + e.message }, 502, origin);
      }

      const geminiKey = env.GEMINI_KEY;
      if (!geminiKey) return json({ error: 'Worker misconfigured — GEMINI_KEY not set.' }, 500, origin);

      const prompt = `Extract the recipe from the following webpage text and return ONLY a valid JSON object — no markdown, no backticks, no explanation, no trailing commas.

Return exactly this structure:
{
  "name": "Recipe Name",
  "description": "One-line tagline",
  "emoji": "🍽",
  "cookTime": "35 min",
  "ingredients": [
    { "qty": "2 cups", "name": "plain flour" },
    { "qty": "1 tsp", "name": "baking powder" }
  ],
  "steps": [
    "Preheat the oven to 180C.",
    "Mix the flour and baking powder."
  ]
}

Rules:
- ingredients: "qty" is quantity+unit only, "name" is the ingredient name only.
- steps: plain strings, one clear action per step.
- cookTime: total time including prep as plain text.
- No trailing commas. No special characters in strings.
- If you cannot find a recipe in the text, return: {"error": "No recipe found on this page."}
- Return ONLY the JSON object, nothing else.

WEBPAGE TEXT:
${pageText}`;

      let geminiRes2;
      try {
        geminiRes2 = await fetch(
          `${GEMINI_BASE}/${GEMINI_MODEL}:generateContent?key=${geminiKey}`,
          {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({
              contents: [{ parts: [{ text: prompt }] }],
              generationConfig: { temperature: 0, maxOutputTokens: 8192 },
            }),
          }
        );
      } catch (e) {
        return json({ error: 'Failed to reach Gemini: ' + e.message }, 502, origin);
      }

      const gData = await geminiRes2.json().catch(() => ({}));
      if (!geminiRes2.ok) {
        return json({ error: gData?.error?.message || 'Gemini error ' + geminiRes2.status }, geminiRes2.status, origin);
      }

      const text = gData.candidates?.[0]?.content?.parts?.[0]?.text || '';
      if (!text) return json({ error: 'Gemini returned no text.' }, 502, origin);

      return json({ text }, 200, origin);
    }

    if (url.pathname !== '/gemini' || request.method !== 'POST') {
      return json({ error: 'Not found. Use POST /gemini' }, 404, origin);
    }

    // ── /gemini endpoint ──────────────────────────────────────────────────────

    const ip = request.headers.get('CF-Connecting-IP') || 'unknown';

    // Rate limit check
    if (isRateLimited(ip)) {
      return json({ error: 'Rate limit exceeded. Please try again later.' }, 429, origin);
    }

    // Auth check — must be either an allowed origin OR carry the plugin key.
    // This runs BEFORE parsing the body or calling Gemini.
    const pluginKey = request.headers.get('X-NarrativeBridge-Key');
    const isPlugin  = pluginKey === 'NB_SHARED_KEY_REDACTED';
    if (!isPlugin && !isAllowedOrigin(origin)) {
      return json({ error: 'Forbidden.' }, 403, origin);
    }

    let body;
    try { body = await request.json(); }
    catch { return json({ error: 'Invalid JSON body.' }, 400, origin); }

    const { prompt, images, config, contents, systemInstruction } = body;

    if (!prompt && !contents) {
      return json({ error: 'Provide either "prompt" (string) or "contents" (array).' }, 400, origin);
    }

    const geminiKey = env.GEMINI_KEY;
    if (!geminiKey) {
      return json({ error: 'Worker misconfigured — GEMINI_KEY secret not set.' }, 500, origin);
    }

    let geminiContents;
    if (contents) {
      geminiContents = contents;
    } else {
      const parts = [];
      if (Array.isArray(images)) {
        for (const img of images) {
          if (img?.data && img?.mimeType) {
            parts.push({ inline_data: { mime_type: img.mimeType, data: img.data } });
          }
        }
      }
      parts.push({ text: prompt });
      geminiContents = [{ parts }];
    }

    const geminiBody = {
      contents: geminiContents,
      generationConfig: {
        temperature: config?.temperature ?? 0.1,
        maxOutputTokens: config?.maxOutputTokens ?? 4096,
      },
    };

    if (systemInstruction) {
      geminiBody.systemInstruction = { parts: [{ text: systemInstruction }] };
    }

    let geminiRes;
    try {
      geminiRes = await fetch(
        `${GEMINI_BASE}/${GEMINI_MODEL}:generateContent?key=${geminiKey}`,
        { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(geminiBody) }
      );
    } catch (e) {
      return json({ error: 'Failed to reach Gemini API: ' + e.message }, 502, origin);
    }

    const geminiData = await geminiRes.json().catch(() => ({}));

    if (!geminiRes.ok) {
      const msg = geminiData?.error?.message || ('Gemini HTTP ' + geminiRes.status);
      return json({ error: msg }, geminiRes.status, origin);
    }

    const text = geminiData.candidates?.[0]?.content?.parts?.[0]?.text || '';
    if (!text) {
      const reason = geminiData.candidates?.[0]?.finishReason || 'unknown';
      return json({ error: `Gemini returned no text (finishReason: ${reason}).` }, 502, origin);
    }

    return json({ text }, 200, origin);
  },
};
