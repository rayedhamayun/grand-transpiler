class Robot {
    power: number = 3;

    name(): string {
        return "robot";
    }

    greet(who: string): void {
        console.log("beep " + who);
    }
}

class Parrot {
    power: number = 1;

    name(): string {
        return "parrot";
    }

    greet(who: string): void {
        console.log("hello " + who);
    }
}

function meet(thing: any, who: string): number {
    thing.greet(who);
    return thing.power * 10;
}

export function run(): void {
    console.log(meet(new Robot(), "cy"));
    console.log(meet(new Parrot(), "di"));
}
