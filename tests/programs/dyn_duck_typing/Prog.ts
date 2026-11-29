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

export function run(): void {
    let thing: any = new Robot();
    console.log(thing.name() + " " + thing.power);
    thing.greet("ann");
    thing = new Parrot();
    console.log(thing.name() + " " + thing.power);
    thing.greet("bob");
}
