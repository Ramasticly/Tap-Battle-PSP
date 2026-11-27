package com.namcobandaigames.dragonballtap.apk;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.widget.Toast;

public class MainActivity extends Activity {

    @Override
    protected void onCreate(Bundle _savedInstanceState) {
        super.onCreate(_savedInstanceState);

        // Redireciona imediatamente para a verdadeira main activity
        Intent i = new Intent(this, DragonballtapActivity.class);
        startActivity(i);

        // Encerra esta activity para não ficar na pilha
        finish();
    }

    // Métodos antigos mantidos (não interferem)
    @Deprecated
    public void showMessage(String _s) {
        Toast.makeText(getApplicationContext(), _s, Toast.LENGTH_SHORT).show();
    }

}