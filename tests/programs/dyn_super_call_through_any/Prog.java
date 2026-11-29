class Base {
    String describe() {
        return "base";
    }
}

class Derived extends Base {
    @Override
    String describe() {
        return super.describe() + "+derived";
    }
}

public class Prog {
    public static void run() {
        Object v = new Base();
        System.out.println(((Base) v).describe());
        v = new Derived();
        System.out.println(((Base) v).describe());
    }
}
