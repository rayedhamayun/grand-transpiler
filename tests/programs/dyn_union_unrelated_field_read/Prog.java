class Truck {
    String label = "truck";
    int wheels = 18;
}

class Bike {
    String label = "bike";
    int wheels = 2;
}

public class Prog {
    static String describe(Object v) {
        if (v instanceof Truck) {
            return ((Truck) v).label + " on " + ((Truck) v).wheels + " wheels";
        }
        return ((Bike) v).label + " on " + ((Bike) v).wheels + " wheels";
    }

    public static void run() {
        System.out.println(describe(new Truck()));
        System.out.println(describe(new Bike()));
    }
}
