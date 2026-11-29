class Alert {
    level: number;
    text: string;

    constructor(level: number, text: string) {
        this.level = level;
        this.text = text;
    }
}

class Logger {
    lines = 0;

    handle(event: any): string {
        this.lines++;
        if (typeof event === "string") {
            return "log: " + event;
        }
        if (typeof event === "number") {
            return "log: reading " + event;
        }
        return "log: alert " + event.text;
    }
}

class Thermostat {
    target = 20;

    handle(event: any): string {
        if (typeof event === "number") {
            const diff = event - this.target;
            return diff > 0 ? "cool by " + diff : diff < 0 ? "heat by " + -diff : "steady";
        }
        if (event === "reset") {
            this.target = 20;
            return "target reset";
        }
        return "ignored";
    }
}

class Pager {
    pages = 0;

    handle(event: any): string {
        if (event instanceof Alert && event.level > 2) {
            this.pages++;
            return "page #" + this.pages + ": " + event.text;
        }
        return "quiet";
    }
}

class Subscription {
    handler: any;
    next: any;

    constructor(handler: any, next: any) {
        this.handler = handler;
        this.next = next;
    }
}

class Bus {
    subs: any = null;
    published = 0;

    subscribe(h: any): void {
        this.subs = new Subscription(h, this.subs);
    }

    publish(event: any): void {
        this.published++;
        let s = this.subs;
        while (s !== null) {
            console.log("  " + s.handler.handle(event));
            s = s.next;
        }
    }
}

export function run(): void {
    const bus = new Bus();
    const log = new Logger();
    const thermo = new Thermostat();
    const pager = new Pager();
    bus.subscribe(log);
    bus.subscribe(thermo);
    bus.subscribe(pager);
    console.log("23:");
    bus.publish(23);
    console.log("boot:");
    bus.publish("boot");
    console.log("minor alert:");
    bus.publish(new Alert(1, "disk 80%"));
    console.log("major alert:");
    bus.publish(new Alert(3, "disk full"));
    thermo.target = 25;
    console.log("18:");
    bus.publish(18);
    console.log("reset:");
    bus.publish("reset");
    console.log(log.lines + " " + pager.pages + " " + bus.published + " " + thermo.target);
}
