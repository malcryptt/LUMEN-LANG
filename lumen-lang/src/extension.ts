import * as vscode from 'vscode';
import { exec } from 'child_process';

export function activate(context: vscode.ExtensionContext) {
    let runDisposable = vscode.commands.registerCommand('lumen.run', () => {
        const editor = vscode.window.activeTextEditor;
        if (!editor) return;

        const path = editor.document.uri.fsPath;
        const terminal = vscode.window.createTerminal('Lumen');
        terminal.show();
        terminal.sendText(`lumen "${path}"`);
    });

    let checkDisposable = vscode.commands.registerCommand('lumen.check', () => {
        const editor = vscode.window.activeTextEditor;
        if (!editor) return;

        const path = editor.document.uri.fsPath;
        exec(`lumen -c "${path}"`, (err, stdout, stderr) => {
            if (err) {
                vscode.window.showErrorMessage(`Lumen Check: ${stderr || stdout || err.message}`);
            } else {
                vscode.window.showInformationMessage('Lumen Check: No syntax errors found.');
            }
        });
    });

    context.subscriptions.push(runDisposable, checkDisposable);

    // Diagnostics on save
    vscode.workspace.onDidSaveTextDocument((document) => {
        if (document.languageId === 'lumen') {
            vscode.commands.executeCommand('lumen.check');
        }
    });
}

export function deactivate() { }