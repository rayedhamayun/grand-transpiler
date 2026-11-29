class Setting {
    key: string;
    value: any;
    next: Setting | null = null;

    constructor(key: string, value: any) {
        this.key = key;
        this.value = value;
    }
}

class Section {
    first: Setting | null = null;
    count = 0;

    find(key: string): Setting | null {
        let s = this.first;
        while (s !== null) {
            if (s.key === key) {
                return s;
            }
            s = s.next;
        }
        return null;
    }

    put(key: string, value: any): Section {
        const found = this.find(key);
        if (found !== null) {
            found.value = value;
            return this;
        }
        const setting = new Setting(key, value);
        if (this.first === null) {
            this.first = setting;
        } else {
            let last = this.first;
            while (last.next !== null) {
                last = last.next;
            }
            last.next = setting;
        }
        this.count++;
        return this;
    }
}

class Path {
    key: string;
    next: Path | null;

    constructor(key: string, next: Path | null) {
        this.key = key;
        this.next = next;
    }
}

function lookup(v: any, path: Path | null): any {
    if (path === null) {
        return v;
    }
    if (!(v instanceof Section)) {
        return null;
    }
    const found = v.find(path.key);
    if (found === null) {
        return null;
    }
    return lookup(found.value, path.next);
}

function getOr(v: any, path: Path | null, fallback: any): any {
    const found = lookup(v, path);
    return found === null ? fallback : found;
}

function merge(base: Section, over: Section): Section {
    const result = new Section();
    let s = base.first;
    while (s !== null) {
        result.put(s.key, s.value);
        s = s.next;
    }
    let o = over.first;
    while (o !== null) {
        const existing = result.find(o.key);
        const value = o.value;
        if (existing !== null && existing.value instanceof Section && value instanceof Section) {
            existing.value = merge(existing.value, value);
        } else {
            result.put(o.key, value);
        }
        o = o.next;
    }
    return result;
}

function dump(section: Section, indent: string): number {
    let lines = 0;
    let s = section.first;
    while (s !== null) {
        const v = s.value;
        if (v instanceof Section) {
            console.log(indent + s.key + ":");
            lines += 1 + dump(v, indent + "  ");
        } else {
            console.log(indent + s.key + " = " + v);
            lines++;
        }
        s = s.next;
    }
    return lines;
}

function show(v: any): string {
    return v instanceof Section ? "[section]" : "" + v;
}

function path2(a: string, b: string): Path {
    return new Path(a, new Path(b, null));
}

export function run(): void {
    const base = new Section().put("name", "app").put("server", new Section().put("host", "localhost").put("port", 80)).put("debug", 0);
    const over = new Section().put("server", new Section().put("port", 8080).put("tls", "on")).put("debug", 1).put("extra", new Section().put("mode", "fast"));
    const merged = merge(base, over);
    console.log(dump(merged, "") + " lines");
    console.log(getOr(merged, path2("server", "port"), -1) + 1);
    console.log(show(getOr(merged, path2("server", "missing"), "n/a")));
    console.log(getOr(merged, new Path("debug", null), 0) + 10);
    console.log(show(getOr(merged, path2("name", "x"), "not a section")));
    console.log(show(getOr(base, path2("server", "port"), -1)) + " " + merged.count + " " + base.count);
}
