class Metric {
    name: string;
    value: number;

    constructor(name: string, value: number) {
        this.name = name;
        this.value = value;
    }
}

class Entry {
    level: number;
    payload: any;
    next: Entry | null = null;

    constructor(level: number, payload: any) {
        this.level = level;
        this.payload = payload;
    }
}

function levelName(level: number): string {
    if (level === 0) {
        return "debug";
    }
    if (level === 1) {
        return "info";
    }
    return level === 2 ? "warn" : "error";
}

class Log {
    minLevel: number;
    first: Entry | null = null;
    last: Entry | null = null;
    debugs = 0;
    infos = 0;
    warns = 0;
    errors = 0;
    dropped = 0;

    constructor(minLevel: number) {
        this.minLevel = minLevel;
    }

    write(level: number, payload: any): void {
        if (level < this.minLevel) {
            this.dropped++;
            return;
        }
        const e = new Entry(level, payload);
        if (this.last === null) {
            this.first = e;
        } else {
            this.last.next = e;
        }
        this.last = e;
        if (level === 0) {
            this.debugs++;
        } else if (level === 1) {
            this.infos++;
        } else if (level === 2) {
            this.warns++;
        } else {
            this.errors++;
        }
    }

    format(e: Entry): string {
        const head = "[" + levelName(e.level) + "] ";
        const p = e.payload;
        if (typeof p === "string") {
            return head + p;
        }
        if (typeof p === "number") {
            return head + "code " + p;
        }
        return head + p.name + "=" + p.value + (p.value > 100 ? " (high)" : "");
    }

    flush(): number {
        let n = 0;
        let e = this.first;
        while (e !== null) {
            console.log(this.format(e));
            n++;
            e = e.next;
        }
        this.first = null;
        this.last = null;
        return n;
    }
}

export function run(): void {
    const log = new Log(1);
    log.write(0, "starting");
    log.write(1, "listening");
    log.write(2, 503);
    log.write(3, new Metric("latency", 250));
    log.write(1, new Metric("users", 12));
    log.write(0, 7);
    console.log(log.flush() + " flushed, " + log.dropped + " dropped");
    log.minLevel = 0;
    log.write(0, "debug on");
    log.write(2, new Metric("queue", 101));
    log.write(1, 200);
    console.log(log.flush() + " flushed");
    console.log(log.debugs + " " + log.infos + " " + log.warns + " " + log.errors);
    console.log(log.flush() + " left");
}
