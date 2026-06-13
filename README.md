# LinkedIn Email Finder in C++

> A C++ LinkedIn email finder: turn any LinkedIn profile URL into the verified business email behind it — returns only valid, deliverable emails (no bounces) via the Tomba /linkedin API.

![hero](docs/hero.png)

## What it does

A small **C++ LinkedIn email finder**. Give it a LinkedIn profile URL and it
calls the [Tomba](https://tomba.io) `/linkedin` API, verifies the result, and
prints the person's real work email — **only when it's a valid, deliverable
address**. The email is **masked by default** so nothing leaks into a log or a
screenshot.

```bash
$ ./lef https://www.linkedin.com/in/satyanadella
{"linkedin": "...satyanadella", "found": true, "email": "s••••••a@microsoft.com",
 "name": "Satya Nadella", "company": "Microsoft", "position": "ceo",
 "score": 100, "status": "valid"}
```

HTTP is done with the system `curl` for HTTPS (no libraries to link) — so there's nothing extra to install beyond
a C++17 compiler + curl.

## Why it's cheaper and better

A LinkedIn-to-email lookup is only worth anything if the address actually
delivers. Most finders hand you "best guesses" and bill you for every one,
bounces included. This one is built the opposite way:

- **Only valid emails come back.** It prints a result **only when
  `status == "valid"`**. Catch-alls, unknowns and dead addresses are dropped
  (noted on stderr, never on stdout) — your output is a clean list of contacts
  you can actually mail.
- **Verification is included, not an upsell.** The 0–100 `score` and SMTP
  `status` come back in the same call. You don't pay twice.
- **A real free tier.** Get a key at **[app.tomba.io](https://app.tomba.io)** —
  50 finds + 50 verifications/month, **no credit card**.
- **No lock-in.** It's one documented GET request and a single C++ file,
  MIT-licensed.

## Quickstart

```bash
git clone https://github.com/tomba-io/linkedin-email-finder-cpp.git
cd linkedin-email-finder-cpp
cp .env.example .env      # paste your Tomba key + secret
```

The program **walks up from the current directory to find that `.env`**, and an
exported `TOMBA_KEY` always wins over the file.

## Run it

```bash
c++ -std=c++17 -O2 -o lef linkedin_email_finder.cpp
```

Then:

```bash
# one profile
./lef https://www.linkedin.com/in/satyanadella

# a whole list on stdin — only the deliverable ones come back
cat examples/linkedin-urls.txt | ./lef
```

## Valid-only by default

```
email found  AND  verification status == "valid"   ->  print the JSON result
anything else (catch-all, unknown, no match, error) ->  skip stdout, note on stderr
```

`stdout` is always a clean stream of deliverable, masked emails — safe to pipe
straight into `> leads.jsonl`. Skipped lookups and network errors show up as
`# ...` lines on `stderr`.

## Why the email is masked

A finder's output ends up in CI logs, shared terminals and screenshots. An
unmasked list of real addresses is what gets you a GDPR complaint or a spam-trap
hit. Masking keeps the tool demoable — you see the match, the `score` and that
it's `valid` — without leaking the address. It happens **before anything is
printed**.

```
alex@clearbit.co      ->  a••x@clearbit.co
satya@microsoft.com   ->  s••••••a@microsoft.com   (first + last char + domain kept)
```

The raw value is right there in the code (`data.email`, before `mask()`) for
consented, lawful workflows.

## The one API call, raw

```bash
curl -sG 'https://api.tomba.io/v1/linkedin' \
     --data-urlencode 'url=https://www.linkedin.com/in/satyanadella' \
     -H "X-Tomba-Key: $TOMBA_KEY" \
     -H "X-Tomba-Secret: $TOMBA_SECRET" | jq .
```

See [`sample_output.json`](./sample_output.json) for real (masked) results.

## More languages

Same finder, one repo per language —
[python](https://github.com/tomba-io/linkedin-email-finder-python) ·
[nodejs](https://github.com/tomba-io/linkedin-email-finder-nodejs) ·
[typescript](https://github.com/tomba-io/linkedin-email-finder-typescript) ·
[golang](https://github.com/tomba-io/linkedin-email-finder-golang) ·
[php](https://github.com/tomba-io/linkedin-email-finder-php) ·
[ruby](https://github.com/tomba-io/linkedin-email-finder-ruby) ·
[java](https://github.com/tomba-io/linkedin-email-finder-java) ·
[csharp](https://github.com/tomba-io/linkedin-email-finder-csharp) ·
[kotlin](https://github.com/tomba-io/linkedin-email-finder-kotlin) ·
[scala](https://github.com/tomba-io/linkedin-email-finder-scala) ·
[rust](https://github.com/tomba-io/linkedin-email-finder-rust) ·
[perl](https://github.com/tomba-io/linkedin-email-finder-perl) ·
[c](https://github.com/tomba-io/linkedin-email-finder-c) ·
[cpp](https://github.com/tomba-io/linkedin-email-finder-cpp) ·
[bash](https://github.com/tomba-io/linkedin-email-finder-bash)

## License

MIT — see [LICENSE](./LICENSE). Use it for consented, lawful outreach and
research. Not affiliated with LinkedIn.
