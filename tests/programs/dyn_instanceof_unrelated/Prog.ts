class Robot {
    charge(): string {
        return "charged";
    }

    name(): string {
        return "robot";
    }
}

class Parrot {
    name(): string {
        return "parrot";
    }
}

function service(thing: any): string {
    if (thing instanceof Robot) {
        return thing.name() + " " + thing.charge();
    }
    return thing.name() + " fed";
}

export function run(): void {
    console.log(service(new Robot()));
    console.log(service(new Parrot()));
}
